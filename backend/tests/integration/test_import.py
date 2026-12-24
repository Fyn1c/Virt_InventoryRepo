"""CSV import tests. Run only on a disposable database."""
import concurrent.futures
import csv
import http.client
import io
import os
import subprocess
import urllib.parse

from common import ApiCase, BASE, call


class ImportTests(ApiCase):
    def data(self, rows, separator=";", bom=False):
        output = io.StringIO(newline="")
        writer = csv.writer(output, delimiter=separator, lineterminator="\r\n")
        writer.writerow(("name", "quantity"))
        writer.writerows(rows)
        return output.getvalue().encode("utf-8-sig" if bom else "utf-8")

    def upload(self, rows=None, raw=None, expected=200, **kwargs):
        return self.api("POST", "/products/import", expected=expected,
                        raw=self.data(rows) if raw is None else raw,
                        content_type=kwargs.pop("content_type", "text/csv; charset=utf-8"),
                        **kwargs)

    def find_new(self, name):
        rows = [row for row in self.search(name) if row["name"] == name]
        self.assertEqual(len(rows), 1)
        path = "/products/" + str(rows[0]["id"])
        self.addCleanup(self.cleanup_product, path)
        return path

    def test_create_restock_status_and_journal(self):
        path, product = self.product("Existing " + self.token)
        self.operation(path, "income", 4)
        self.operation(path, "write_down", 4)
        self.assertEqual(self.assert_stock(path, 0)["status"], 2)
        reserved, other = self.product("Reserved " + self.token)
        self.operation(reserved, "income", 3)
        self.operation(reserved, "moving", 3, targetStatus=3)
        name = 'Стол, "белый"; ' + self.token
        rows = [(" " + product["name"] + " ", 5), (name, 7), (other["name"], 2)]
        result = self.upload(raw=self.data(rows, bom=True))
        new_path = self.find_new(name)
        self.assertEqual(result, {"imported": 3, "created": 1, "updated": 2})
        for item, stock, status, qty in [(path, 5, 1, 5), (new_path, 7, 1, 7),
                                         (reserved, 5, 3, 2)]:
            detail = self.assert_stock(item, stock)
            self.assertEqual(detail["status"], status)
            op = detail["operations"][0]
            self.assertEqual((op["type"], op["quantity"], op["statusId"], op["fromStatus"]),
                             ("income", qty, status, None))
            self.assertIn(op, self.api("GET", "/operations"))
        self.api("DELETE", new_path, expected=400)
        self.assertEqual(self.upload([(name, 2)]), {"imported": 1, "created": 0, "updated": 1})
        self.assert_stock(new_path, 9)

    def test_invalid_file_is_atomic(self):
        path, product = self.product()
        self.operation(path, "income", 3)
        before = self.api("GET", path)
        new_name = "new " + self.token
        for invalid_name, quantity in [("", 1), ("я" * 201, 1), ("\u00a0", 1),
                                       ("name\x00", 1), ("name\nline", 1),
                                       ("=1+1", 1), ("\u00a0@SUM(1)", 1),
                                       ("\uff1d1", 1), ("bad", 0), ("bad", -1),
                                       ("bad", "1.5"), ("bad", "100001")]:
            with self.subTest(name=invalid_name, quantity=quantity):
                result = self.upload([(product["name"], 2), (new_name, 1),
                                      (invalid_name, quantity)], expected=400)
                self.assertEqual(result["fields"][0]["field"], "row.4")
        self.upload([(new_name, 1), (" " + new_name + " ", 2)], expected=400)
        for raw in (b"", b"wrong;header\nx;1", b"name;quantity\n\xff;1", b"name;quantity\n\"x;1",
                    b"name;quantity\nname;1;2", b"name;quantity\nname;1\n\n"):
            self.upload(raw=raw, expected=400)
        self.assertEqual(self.api("GET", path), before)
        self.assertEqual(self.search(new_name), [])

    def test_stock_limit_is_atomic(self):
        path, product = self.product()
        self.operation(path, "income", 100000)
        before = self.api("GET", path)
        name = "new " + self.token
        self.upload([(name, 1), (product["name"], 1)], expected=400)
        self.assertEqual(self.search(name), [])
        self.assertEqual(self.api("GET", path), before)
        self.upload([(name, 1000000)], expected=400)
        self.assertEqual(self.search(name), [])

    def test_csv_quotes_and_sql_literal(self):
        name = "O'Reilly %_ ; \" x, " + self.token
        result = self.upload(raw=self.data([(name, 1)], separator=","), content_type="text/csv")
        new_path = self.find_new(name)
        self.assertEqual(result["created"], 1)
        self.assert_stock(new_path, 1)
        self.assertEqual(self.api("GET", new_path)["name"], name)

    def test_import_and_manual_create_are_serialized(self):
        name = "race " + self.token
        raw = self.data([(name, 3)])
        with concurrent.futures.ThreadPoolExecutor(3) as pool:
            one = pool.submit(call, "POST", "/products/import", raw=raw, content_type="text/csv")
            two = pool.submit(call, "POST", "/products/import", raw=raw, content_type="text/csv")
            manual = pool.submit(call, "POST", "/products", {"name": name})
            a, b, c = one.result(), two.result(), manual.result()
        path = self.find_new(name)
        self.assertEqual([a[0], b[0]], [200, 200])
        self.assertIn(c[0], (201, 400))
        self.assertEqual(a[1]["created"] + b[1]["created"] + (c[0] == 201), 1)
        self.assert_stock(path, 6)
        self.api("POST", "/products", {"name": " " + name + " "}, 400)

    def test_import_and_expense_are_serialized(self):
        path, product = self.product()
        self.operation(path, "income", 5)
        with concurrent.futures.ThreadPoolExecutor(2) as pool:
            imported = pool.submit(call, "POST", "/products/import",
                                   raw=self.data([(product["name"], 3)]), content_type="text/csv")
            expense = pool.submit(call, "POST", path + "/operations",
                                  {"type": "write_down", "quantity": 5})
            self.assertEqual(imported.result()[0], 200)
            self.assertEqual(expense.result()[0], 201)
        self.assertEqual(self.assert_stock(path, 3)["status"], 1)

    def test_http_policy(self):
        name = "blocked " + self.token
        body = self.data([(name, 1)])
        for headers in ({"Sec-Fetch-Site": "cross-site"},
                        {"Origin": "https://untrusted.invalid"},
                        {"Sec-Fetch-Site": "same-origin", "Origin": "https://untrusted.invalid"}):
            self.upload(raw=body, expected=403, headers=headers)
        self.upload(raw=body, expected=400, content_type="application/json")
        self.upload(raw=body, expected=400, content_type="text/csv; charset=windows-1251")
        self.upload(raw=body, expected=400, headers={"Content-Encoding": "gzip"})
        self.api("POST", "/products/import?x=1", expected=400, raw=body, content_type="text/csv")
        self.api("GET", "/products/import", expected=404)
        self.api("DELETE", "/products/import", expected=404)
        self.api("POST", "/products", expected=400, raw=body, content_type="text/csv")
        self.assertEqual(self.search(name), [])

    def test_body_and_row_limits(self):
        rows = [(self.token + str(i) + "я" * 150, 1) for i in range(220)]
        rows.append(("bad", 0))
        raw = self.data(rows)
        self.assertGreater(len(raw), 65536)
        result = self.upload(raw=raw, expected=400)
        self.assertEqual(result["fields"][0]["field"], "row.222")
        self.assertEqual(self.search(self.token), [])
        raw = self.data([(str(i), 1) for i in range(1001)])
        result = self.upload(raw=raw, expected=400)
        self.assertEqual(result["fields"][0]["field"], "row.1002")
        url = urllib.parse.urlsplit(BASE)
        if url.scheme == "http":
            for path, limit, content in [("/api/products/import", 1048576, "text/csv"),
                                         ("/api/products", 65536, "application/json")]:
                connection = http.client.HTTPConnection(url.hostname, url.port or 80, timeout=10)
                try:
                    connection.putrequest("POST", path)
                    connection.putheader("Content-Type", content)
                    connection.putheader("Content-Length", str(limit + 1))
                    connection.endheaders()
                    response = connection.getresponse()
                    self.assertEqual(response.status, 400)
                    response.read()
                finally:
                    connection.close()
        self.assertEqual(self.api("GET", "/statuses"), {"statuses": [1, 2, 3]})

    def test_valid_body_above_json_limit(self):
        rows = [(self.token + str(i) + "📦" * 165, 1) for i in range(100)]
        raw = self.data(rows)
        self.assertGreater(len(raw), 65536)
        reply = self.upload(raw=raw)
        found = self.search(self.token)
        for row in found:
            self.addCleanup(self.cleanup_product, "/products/" + str(row["id"]))
        self.assertEqual(reply, {"imported": 100, "created": 100, "updated": 0})
        self.assertEqual({row["name"] for row in found}, {name for name, _ in rows})
        self.assertTrue(all(row["stock"] == 1 for row in found))

    def test_optional_db_phase_rollback(self):
        if os.getenv("INVENTORY_TEST_DB_FIXTURES") != "1":
            self.skipTest("Set INVENTORY_TEST_DB_FIXTURES=1 with disposable DB_* variables")
        name = "legacy-" + self.token
        other = "before-" + self.token
        env = dict(os.environ, PGPASSWORD=os.environ["DB_PASSWORD"])
        args = ["psql", "-X", "-v", "ON_ERROR_STOP=1", "-h", os.environ["DB_HOST"],
                "-p", os.environ.get("DB_PORT", "5432"), "-U", os.environ["DB_USER"],
                "-d", os.environ["DB_NAME"], "-v", "name=" + name, "-v", "other=" + other]

        def sql(statement):
            subprocess.run(args, input=statement, text=True, env=env, check=True,
                           stdout=subprocess.DEVNULL, timeout=10)

        self.addCleanup(sql, "DELETE FROM test_products WHERE name IN (:'name', :'other');")
        sql("INSERT INTO test_products(name,status) VALUES (:'name','on warehouse'), (:'name','on warehouse');")
        self.upload([(other, 2), (name, 4)], expected=400)
        self.assertEqual(self.search(other), [])
        for row in self.search(name):
            self.assert_stock("/products/" + str(row["id"]), 0)
