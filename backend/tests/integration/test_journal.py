import concurrent.futures
import csv
import io
import os
import urllib.request

from common import ApiCase, BASE, call


class JournalTests(ApiCase):
    def export(self, query):
        with urllib.request.urlopen(BASE + "/api/operations/export?" + query, timeout=10) as result:
            self.assertEqual(result.headers.get_content_type(), "text/csv")
            self.assertIn("attachment", result.headers["Content-Disposition"])
            return list(csv.DictReader(io.StringIO(result.read().decode("utf-8-sig"))))

    def test_move_total(self):
        path, _ = self.product()
        self.operation(path, "income", 7)
        self.operation(path, "moving", 3, 400, targetStatus=3)
        self.assertEqual(self.assert_stock(path, 7)["status"], 1)
        move = self.api("POST", path + "/operations", {"type": "moving", "targetStatus": 3}, 201)
        self.assertEqual(move["quantity"], 7)
        self.operation(path, "income", 99993)
        move = self.api("POST", path + "/operations", {"type": "moving", "targetStatus": 1}, 201)
        self.assertEqual(move["quantity"], 100000)
        self.assertEqual(self.assert_stock(path, 100000)["status"], 1)

    def test_stock_limit(self):
        path, _ = self.product()
        self.operation(path, "income", 100000)
        before = self.api("GET", path)
        self.operation(path, "income", 1, 400)
        self.operation(path, "income", 1000000, 400)
        self.assertEqual(self.api("GET", path), before)
        self.operation(path, "moving", 100000, targetStatus=3)
        self.assertEqual(self.assert_stock(path, 100000)["status"], 3)

    def test_concurrent_stock_limit(self):
        path, _ = self.product()
        self.operation(path, "income", 99999)
        with concurrent.futures.ThreadPoolExecutor(2) as pool:
            requests = [pool.submit(call, "POST", path + "/operations",
                                    {"type": "income", "quantity": 1}) for _ in range(2)]
            self.assertEqual(sorted(r.result()[0] for r in requests), [201, 400])
        self.assert_stock(path, 100000)

    def test_filters_csv(self):
        path, p = self.product('=Стол, "Б" ' + self.token)
        other, _ = self.product()
        self.operation(other, "income", 5)
        income = self.operation(path, "income", 2)
        self.operation(path, "write_down", 1)
        query = "productId=" + str(p["id"]) + "&type=income"
        self.assertEqual(self.api("GET", "/operations?" + query), [income])
        rows = self.export(query)
        self.assertEqual(len(rows), 1)
        self.assertEqual(rows[0]["name"], "'" + p["name"])
        self.assertEqual(self.export(query.replace("income", "moving")), [])
        self.assertIn(income, self.api("GET", "/operations?type=income"))

    def test_invalid_queries(self):
        for endpoint in ("/operations?", "/operations/export?"):
            for query in ("type=bad", "type=", "type=income&%74ype=moving",
                          "productId=0", "productId=1&productId=2", "unknown=1", "type=%FF"):
                self.api("GET", endpoint + query, expected=400)

    def test_comment(self):
        path, product = self.product()
        for value in (None, 42, "  ", "a\nb", "я" * 501):
            self.operation(path, "income", 1, 400, comment=value)
        comment = 'Поставка, "Север"'
        status, op = call("POST", path + "/operations",
                          {"type": "income", "quantity": 1, "comment": comment})
        if status == 503 and not os.getenv("EXPECT_COMMENTS"):
            self.assertEqual(op["code"], "comments_unavailable")
            self.assertEqual(self.assert_stock(path, 0)["operations"], [])
            return
        self.assertEqual(status, 201)
        self.assertEqual(op["comment"], comment)
        self.assertIn(op, self.api("GET", path)["operations"])
        query = "productId=" + str(product["id"])
        self.assertEqual(self.api("GET", "/operations?" + query), [op])
        self.assertEqual(self.export(query)[0]["comment"], comment)

    def test_concurrent_delete_income(self):
        path, _ = self.product()
        with concurrent.futures.ThreadPoolExecutor(2) as pool:
            delete = pool.submit(call, "DELETE", path)
            income = pool.submit(call, "POST", path + "/operations",
                                 {"type": "income", "quantity": 2})
            result = delete.result()[0], income.result()[0]
        self.assertIn(result, [(204, 404), (400, 201)])
        if result[0] == 400:
            self.assert_stock(path, 2)
        else:
            self.api("GET", path, expected=404)
