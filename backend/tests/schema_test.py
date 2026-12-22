"""Optional independent schema test: python3 -m pip install jsonschema."""
import json
from pathlib import Path
import unittest

from jsonschema import Draft7Validator

header = (Path(__file__).resolve().parents[1] / "include/json_schemas.h").read_text()
schema = json.loads(header.split('R"SCHEMA(', 1)[1].split(')SCHEMA"', 1)[0])


class SchemaTests(unittest.TestCase):
    def test_schema_is_valid_draft7(self):
        Draft7Validator.check_schema(schema)

    def valid(self, name, instance):
        root = dict(schema, **{"$ref": "#/definitions/" + name})
        return Draft7Validator(root).is_valid(instance)

    def test_request_shapes(self):
        self.assertTrue(self.valid("productCreate", {"name": "я" * 200}))
        self.assertFalse(self.valid("productCreate", {"name": "я" * 201}))
        self.assertFalse(self.valid("productCreate", {"name": "x", "id": 1}))
        self.assertTrue(self.valid("operationCreate", {"type": "moving", "targetStatus": 3}))
        self.assertFalse(self.valid("operationCreate", {"type": "income", "quantity": 0}))
        self.assertFalse(self.valid("operationCreate", {"type": "income", "quantity": True}))
        self.assertFalse(self.valid("productQuery", {"search": "a" * 201}))
        self.assertFalse(self.valid("productQuery", {"sort": "bad"}))

    def test_response_shapes(self):
        self.assertTrue(self.valid("importResult", {"imported": 3, "created": 1, "updated": 2}))
        self.assertFalse(self.valid("importResult", {"imported": 1001, "created": 1001, "updated": 0}))
        self.assertFalse(self.valid("importResult", {"imported": True, "created": 1, "updated": 0}))
        self.assertTrue(self.valid("statuses", {"statuses": [1, 2, 3]}))
        self.assertFalse(self.valid("statuses", {"statuses": [1, 2, 4]}))
        self.assertTrue(self.valid("operationList", []))
        self.assertTrue(self.valid("productList", []))
        self.assertFalse(self.valid("product", {"id": 1}))
        self.assertTrue(self.valid("error", {"code": "internal_error", "message": "Error"}))
        self.assertFalse(self.valid("error", {"code": "internal_error"}))


if __name__ == "__main__":
    unittest.main()
