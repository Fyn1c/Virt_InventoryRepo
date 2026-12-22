"""HTTP helpers. Use only a disposable database, never production data."""
import json
import os
import time
import unittest
import urllib.error
import urllib.parse
import urllib.request
import uuid

BASE = os.environ.get("INVENTORY_TEST_URL", "http://127.0.0.1:8080").rstrip("/")


def call(method, path, body=None, raw=None, content_type="application/json",
         headers=None, retry_rate_limit=True):
    data = raw if raw is not None else (None if body is None else json.dumps(body).encode())
    request = urllib.request.Request(BASE + "/api" + path, data=data, method=method,
                                     headers={"Content-Type": content_type, **(headers or {})})
    # The server intentionally rate-limits all clients. Only an explicit
    # pre-write 429 may be retried; never retry a timeout or unknown outcome.
    for attempt in range(6):
        try:
            response = urllib.request.urlopen(request, timeout=30)
        except urllib.error.HTTPError as error:
            response = error
        except urllib.error.URLError as error:
            raise RuntimeError(f"API недоступен по адресу {BASE}") from error
        with response:
            payload = response.read()
            status = response.code
            decoded = json.loads(payload) if payload else None
        if (retry_rate_limit and status == 429 and isinstance(decoded, dict)
                and decoded.get("code") == "rate_limited" and attempt < 5):
            time.sleep(1.05)
            continue
        return status, decoded


class ApiCase(unittest.TestCase):
    def setUp(self):
        self.token = uuid.uuid4().hex

    def api(self, method, path, body=None, expected=200, **kwargs):
        status, response = call(method, path, body, **kwargs)
        self.assertEqual(status, expected, (method, path, response))
        if expected >= 400:
            self.assertIsInstance(response["code"], str)
            self.assertIsInstance(response["message"], str)
            if expected == 400:
                self.assertTrue(response["fields"])
                for field in response["fields"]:
                    self.assertTrue(field["field"] and field["message"])
        return response

    def product(self, name=None):
        result = self.api("POST", "/products", {"name": name or self.token}, 201)
        path = "/products/" + str(result["id"])
        self.addCleanup(self.cleanup_product, path)
        return path, result

    def cleanup_product(self, path):
        status, response = call("GET", path)
        if status == 404:
            return
        self.assertEqual(status, 200)
        stock = response["stock"]
        while stock > 0:
            amount = min(stock, 100000)
            self.operation(path, "write_down", amount)
            stock -= amount
        status, response = call("DELETE", path)
        self.assertIn(status, (204, 404), response)

    def operation(self, path, kind, quantity=1, expected=201, **kwargs):
        return self.api("POST", path + "/operations",
                        dict(type=kind, quantity=quantity, **kwargs), expected)

    def search(self, text):
        return self.api("GET", "/products?" + urllib.parse.urlencode({"search": text}))

    def assert_stock(self, path, stock):
        product = self.api("GET", path)
        self.assertEqual(product["stock"], stock)
        self.assertEqual(product["remains"], stock)
        listing = self.api("GET", "/products")
        row = next(item for item in listing if item["id"] == product["id"])
        self.assertEqual(row["stock"], stock)
        self.assertEqual(row["remains"], stock)
        return product
