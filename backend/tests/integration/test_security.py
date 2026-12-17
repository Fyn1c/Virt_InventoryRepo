import http.client
import socket
import time
import urllib.parse

from common import ApiCase, BASE


class SecurityTests(ApiCase):
    def test_invalid_bodies_do_not_write(self):
        path, _ = self.product()
        before = self.api("GET", path)
        for quantity in (0, -1, 1.0, 1.5, 100001, 2**64 - 1, True, "1", None):
            with self.subTest(quantity=quantity):
                self.operation(path, "income", quantity, 400)
        for status in (0, 4, True, 1.0, "1", None, 2**64 - 1):
            self.operation(path, "moving", 1, 400, targetStatus=status)
        for body in ({"type": "moving"}, {"type": "income"},
                     {"type": "income", "quantity": 1, "stock": 999},
                     {"type": "income", "quantity": 1, "targetStatus": 2}):
            self.api("POST", path + "/operations", body, 400)
        for raw in (b'{"type":"income","quantity":1,"quantity":2}', b'{',
                    b'[' * 1000 + b']' * 1000, b'{"type":"income","quantity":1}\x00x',
                    b'{"type":"income","quantity":1e9999}'):
            self.api("POST", path + "/operations", expected=400, raw=raw)
        self.api("POST", path + "/operations", {"type": "income", "quantity": 1}, 400,
                 content_type="text/plain")
        self.assertEqual(self.api("GET", path), before)
        self.operation(path, "income", 100000)
        self.assert_stock(path, 100000)

    def test_product_validation(self):
        for name in ("", " ", "\u00a0", "я" * 201, "a\x00b", "a\nb", 123, True, None):
            self.api("POST", "/products", {"name": name}, 400)
        self.api("POST", "/products", {"name": self.token, "status": 3}, 400)
        self.assertEqual(self.search(self.token), [])
        self.product("я" * 200)

    def test_search_is_literal_and_bounded(self):
        path, product = self.product("O'Reilly %_ &+ " + self.token)
        self.assertIn(product["id"], [row["id"] for row in self.search("O'Reilly %_ &+")])
        self.assertEqual(self.search("' OR 1=1 -- " + self.token), [])
        self.assertEqual(self.search("%_" + self.token), [])
        for query in ("search=%", "search=%GG", "search=%FF", "search=%C0%AF", "search=%00",
                      "search=%0A", "search=%C2%85", "search=a&search=b", "search=a&%73earch=b",
                      "sort=bad", "search=a&unknown=x", "search=" + "a" * 201,
                      "search=" + "a" * 4100):
            with self.subTest(query=query[:50]):
                self.api("GET", "/products?" + query, expected=400)
                self.assertEqual(self.api("GET", "/statuses")["statuses"], [1, 2, 3])
        self.assert_stock(path, 0)

    def test_oversized_body(self):
        # Send only headers: the parser must reject the declared size immediately.
        url = urllib.parse.urlsplit(BASE)
        if url.scheme != "http":
            self.skipTest("Direct HTTP backend required")
        connection = http.client.HTTPConnection(url.hostname, url.port or 80, timeout=10)
        try:
            connection.putrequest("POST", "/api/products")
            connection.putheader("Content-Type", "application/json")
            connection.putheader("Content-Length", "65537")
            connection.endheaders()
            response = connection.getresponse()
            self.assertEqual(response.status, 400)
            response.read()
        finally:
            connection.close()
        self.assertEqual(self.api("GET", "/statuses")["statuses"], [1, 2, 3])

    def test_bad_ids(self):
        for identifier in ("0", "-1", "abc", "1.0", "2147483648", "1%00"):
            self.api("GET", "/products/" + identifier, expected=400)

    def test_slow_connections(self):
        # Direct HTTP backend only. Four incomplete requests must time out.
        url = urllib.parse.urlsplit(BASE)
        if url.scheme != "http":
            self.skipTest("Direct HTTP backend required")
        sockets = []
        try:
            for _ in range(4):
                sock = socket.create_connection((url.hostname, url.port or 80), timeout=5)
                sockets.append(sock)
                sock.sendall(b"GET /api/statuses HTTP/1.1\r\nHost: localhost\r\n")
            time.sleep(6)
            for sock in sockets:
                sock.settimeout(2)
                try:
                    self.assertEqual(sock.recv(1), b"")
                except ConnectionResetError:
                    pass
            self.assertEqual(self.api("GET", "/statuses")["statuses"], [1, 2, 3])
        finally:
            for sock in sockets:
                sock.close()
