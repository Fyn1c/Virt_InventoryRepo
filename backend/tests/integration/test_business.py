import concurrent.futures

from common import ApiCase, call


class BusinessTests(ApiCase):
    def test_create_and_delete(self):
        path, product = self.product("  Chair " + self.token + "  ")
        self.assertEqual(product["name"], "Chair " + self.token)
        self.assertEqual(product["status"], 1)
        self.assertEqual(product["statusId"], 1)
        self.assertEqual(self.assert_stock(path, 0)["operations"], [])
        operation = self.operation(path, "income", 7)
        before = self.api("GET", path)
        self.api("DELETE", path, expected=400)
        self.assertEqual(before, self.api("GET", path))
        self.operation(path, "write_down", 7)
        self.api("DELETE", path, expected=204)
        self.api("GET", path, expected=404)
        self.api("DELETE", path, expected=404)
        self.operation(path, "income", expected=404)
        self.assertNotIn(operation["id"], [op["id"] for op in self.api("GET", "/operations")])

    def test_stock_and_rejected_expense(self):
        path, _ = self.product()
        self.operation(path, "write_down", 1, 400)
        self.assert_stock(path, 0)
        self.operation(path, "income", 7)
        before = self.assert_stock(path, 7)
        error = self.operation(path, "write_down", 8, 400)
        self.assertEqual(error["code"], "insufficient_stock")
        self.assertEqual(self.api("GET", path), before)
        partial = self.operation(path, "write_down", 5)
        self.assert_result_status(path, partial, 2, 1, 1)
        complete = self.operation(path, "расход", 2)
        self.assert_result_status(path, complete, 0, 1, 2)
        before = self.api("GET", path)
        self.operation(path, "write_down", 1, 400)
        self.assertEqual(self.api("GET", path), before)
        restock = self.operation(path, "income", 3)
        self.assert_result_status(path, restock, 3, None, 1)
        # The journal must retain the original result, not the current status.
        self.assertIn(complete, self.api("GET", "/operations"))
        self.assertIn(complete, self.api("GET", path)["operations"])

    def assert_result_status(self, path, operation, stock, previous, status):
        for key in ("status", "statusId", "resultStatus", "toStatus", "targetStatus"):
            self.assertIs(type(operation[key]), int)
            self.assertEqual(operation[key], status)
        self.assertEqual(operation["fromStatus"], previous)
        self.assertEqual(operation["previousStatus"], previous)
        detail = self.assert_stock(path, stock)
        self.assertEqual(detail["status"], status)
        self.assertEqual(detail["statusId"], status)
        row = next(row for row in self.api("GET", "/products") if row["id"] == detail["id"])
        self.assertEqual(row["status"], status)
        self.assertEqual(row["statusId"], status)
        self.assertIn(operation, detail["operations"])
        self.assertIn(operation, self.api("GET", "/operations"))

    def test_expense_after_move(self):
        path, _ = self.product()
        self.operation(path, "income", 7)
        self.operation(path, "moving", 7, targetStatus=3)
        partial = self.operation(path, "write_down", 5)
        self.assert_result_status(path, partial, 2, 3, 1)
        complete = self.operation(path, "write_down", 2)
        self.assert_result_status(path, complete, 0, 1, 2)

    def test_concurrent_complete_expense(self):
        path, _ = self.product()
        self.operation(path, "income", 7)

        def expense(quantity):
            return call("POST", path + "/operations",
                        {"type": "write_down", "quantity": quantity})

        with concurrent.futures.ThreadPoolExecutor(2) as pool:
            results = list(pool.map(expense, (3, 4)))
        self.assertEqual([code for code, _ in results], [201, 201])
        self.assertEqual(sorted(op["targetStatus"] for _, op in results), [1, 2])
        self.assertEqual(self.assert_stock(path, 0)["status"], 2)

    def test_statuses_move_and_journal(self):
        path, product = self.product()
        self.assertEqual(self.api("GET", "/statuses"), {"statuses": [1, 2, 3]})
        self.operation(path, "income", 7)
        for previous, target in [(1, 2), (2, 3), (3, 1)]:
            operation = self.operation(path, "moving", 7, targetStatus=target)
            self.assertEqual(operation["fromStatus"], previous)
            for key in ("status", "statusId", "toStatus", "targetStatus", "resultStatus"):
                self.assertEqual(operation[key], target)
                self.assertIs(type(operation[key]), int)
            self.assertEqual(operation["type"], "moving")
            detail = self.assert_stock(path, 7)
            self.assertEqual(detail["status"], target)
            self.assertEqual(next(row for row in self.api("GET", "/products")
                                  if row["id"] == product["id"])["status"], target)
            self.assertIn(operation, detail["operations"])
            journal = self.api("GET", "/operations")
            self.assertIn(operation, journal)
            self.assertEqual(journal, sorted(journal, key=lambda op: (op["createdAt"], op["id"]), reverse=True))
        self.api("POST", path + "/operations", {"type": "перемещение", "targetStatus": "В резерве"}, 201)
        self.assert_stock(path, 7)

    def test_search_and_sort(self):
        _, desk = self.product("Стол письменный " + self.token)
        _, chair = self.product("Стул " + self.token)
        ids = [row["id"] for row in self.search("стол")]
        self.assertIn(desk["id"], ids)
        self.assertNotIn(chair["id"], ids)
        self.assertEqual(self.search(self.token + "-missing"), [])
        rows = self.api("GET", "/products?sort=stock")
        self.assertEqual([row["stock"] for row in rows], sorted(row["stock"] for row in rows))
        self.api("GET", "/products?sort=name")

    def test_concurrent_expense(self):
        path, _ = self.product()
        self.operation(path, "income", 7)
        def expense(_):
            return call("POST", path + "/operations", {"type": "write_down", "quantity": 5})
        with concurrent.futures.ThreadPoolExecutor(2) as pool:
            results = list(pool.map(expense, range(2)))
        self.assertEqual(sorted(status for status, _ in results), [201, 400])
        self.assertEqual(next(body for status, body in results if status == 400)["code"], "insufficient_stock")
        self.assert_stock(path, 2)

    def test_move_zero_stock(self):
        path, _ = self.product()
        self.operation(path, "moving", 1, 400, targetStatus=2)
        self.assertEqual(self.assert_stock(path, 0)["operations"], [])

    def test_concurrent_income(self):
        path, _ = self.product()
        def income(_):
            return call("POST", path + "/operations", {"type": "income", "quantity": 3})
        with concurrent.futures.ThreadPoolExecutor(4) as pool:
            results = list(pool.map(income, range(4)))
        self.assertEqual([status for status, _ in results], [201] * 4)
        self.assert_stock(path, 12)
