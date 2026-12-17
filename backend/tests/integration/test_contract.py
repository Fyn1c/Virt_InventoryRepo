from datetime import datetime

from common import ApiCase


class ContractTests(ApiCase):
    def check_product(self, product, detail=False):
        keys = {"id", "name", "status", "statusId", "stock", "remains", "createdAt", "actions"}
        if detail:
            keys.add("operations")
        self.assertEqual(set(product), keys)
        for key in ("id", "status", "statusId", "stock", "remains"):
            self.assertIs(type(product[key]), int)
        self.assertIn(product["status"], (1, 2, 3))
        self.assertEqual(product["status"], product["statusId"])
        self.assertEqual(product["stock"], product["remains"])
        self.assertGreaterEqual(product["stock"], 0)
        self.assertTrue(product["name"])
        self.assertEqual(product["actions"], "")
        self.assertTrue(product["createdAt"].endswith("Z"))
        datetime.fromisoformat(product["createdAt"].replace("Z", "+00:00"))

    def check_operation(self, operation):
        keys = {"id", "productId", "productName", "name", "type", "quantity", "createdAt", "date",
                "status", "statusId", "resultStatus", "previousStatus", "fromStatus", "toStatus", "targetStatus"}
        self.assertEqual(set(operation), keys)
        self.assertIs(type(operation["id"]), int)
        self.assertIs(type(operation["productId"]), int)
        self.assertEqual(operation["name"], operation["productName"])
        self.assertEqual(operation["date"], operation["createdAt"])
        self.assertTrue(operation["date"].endswith("Z"))
        datetime.fromisoformat(operation["date"].replace("Z", "+00:00"))
        self.assertIn(operation["type"], ("income", "write_down", "moving"))
        if operation["quantity"] is None:
            self.assertEqual(operation["type"], "moving")
        else:
            self.assertIs(type(operation["quantity"]), int)
            self.assertTrue(1 <= operation["quantity"] <= 100000)
        for key in ("status", "statusId", "resultStatus", "previousStatus", "fromStatus", "toStatus", "targetStatus"):
            if operation[key] is not None:
                self.assertIs(type(operation[key]), int)
                self.assertIn(operation[key], (1, 2, 3))
        for key in ("statusId", "resultStatus", "toStatus", "targetStatus"):
            self.assertEqual(operation[key], operation["status"])
        self.assertEqual(operation["fromStatus"], operation["previousStatus"])
        if operation["type"] == "moving":
            self.assertIsNotNone(operation["fromStatus"])
            self.assertIsNotNone(operation["toStatus"])

    def test_all_response_shapes(self):
        path, product = self.product()
        self.check_product(product)
        for kind, fields in (("income", {}), ("moving", {"targetStatus": 3}), ("write_down", {})):
            self.check_operation(self.operation(path, kind, 1, **fields))
        detail = self.api("GET", path)
        self.check_product(detail, detail=True)
        for op in detail["operations"]:
            self.check_operation(op)
            self.assertEqual(op["productId"], detail["id"])
        for row in self.api("GET", "/products"):
            self.check_product(row)
        for op in self.api("GET", "/operations"):
            self.check_operation(op)
