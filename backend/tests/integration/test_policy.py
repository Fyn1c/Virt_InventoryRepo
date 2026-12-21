import http.client
import json
import urllib.parse

from common import ApiCase, BASE


class PolicyTests(ApiCase):
    def request_direct(self, method, path, expected, headers=None):
        url = urllib.parse.urlsplit(BASE)
        client = (http.client.HTTPSConnection if url.scheme == "https"
                  else http.client.HTTPConnection)
        connection = client(url.hostname, url.port, timeout=10)
        try:
            connection.request(method, path, headers=headers or {})
            response = connection.getresponse()
            body = json.loads(response.read())
            self.assertEqual(response.status, expected, path)
            self.assertEqual(response.getheader("X-Frame-Options"), "DENY")
            self.assertEqual(response.getheader("Cache-Control"), "no-store")
            if expected >= 400:
                self.assertIn("code", body)
        finally:
            connection.close()

    def test_only_public_routes(self):
        for path in ("/admin", "/admin/", "/api/admin", "/api/admin/users",
                     "/admin.html", "/unknown", "/api/debug"):
            self.request_direct("GET", path, 404)
        for path in ("/%61dmin", "//admin", "/api/../admin"):
            self.request_direct("GET", path, 400)
        self.request_direct("GET", "/api/statuses", 200)

    def test_method_policy(self):
        for method in ("PUT", "PATCH", "TRACE"):
            self.request_direct(method, "/api/products", 404)
        self.request_direct("GET", "/api/statuses", 400,
                            {"X-HTTP-Method-Override": "DELETE"})

    def test_browser_write_policy(self):
        path, product = self.product()
        for headers in ({"Sec-Fetch-Site": "cross-site"}, {"Origin": "null"}):
            self.request_direct("DELETE", "/api" + path, 403, headers)
        self.assertEqual(self.api("GET", path)["id"], product["id"])
