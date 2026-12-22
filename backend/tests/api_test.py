"""Run integration tests against a disposable, directly exposed backend."""
import argparse
import os
from pathlib import Path
import sys
import unittest


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("url", nargs="?", default = "http://127.0.0.1:8080")
    parser.add_argument("--empty-db", action = "store_true", help="Require an init-only database before tests")
    parser.add_argument("--seeded-db", action="store_true", help="Check the original seed before tests")
    args = parser.parse_args()
    if args.empty_db and args.seeded_db:
        parser.error("Choose only one database mode")
    os.environ["INVENTORY_TEST_URL"] = args.url
    folder = Path(__file__).resolve().parent / "integration"
    sys.path.insert(0, str(folder))
    from common import call
    if args.empty_db:
        for path in ("/products", "/operations"):
            if call("GET", path) != (200, []):
                sys.exit("Expected an empty database. No data has been deleted.")
        print("Empty products and journal checks passed")
    if args.seeded_db:
        status, products = call("GET", "/products")
        journal_status, operations = call("GET", "/operations")
        if status != 200 or journal_status != 200:
            sys.exit("Seed API unavailable")
        if not (10 <= len(products) <= 15 and 40 <= len(operations) <= 60):
            sys.exit(f"Seed count outside TZ: {len(products)} products, {len(operations)} operations")
        if not any(row["stock"] == 0 for row in products) or not any(row["stock"] > 0 for row in products):
            sys.exit("Seed must include zero and positive stock")
        balances = {p["id"]: 0 for p in products}
        states = {p["id"]: 1 for p in products}
        for op in reversed(operations):
            key = op["productId"]
            qty = op["quantity"]
            if not isinstance(qty, int) or not 1 <= qty <= 100000:
                sys.exit("Invalid seed quantity")
            if op["type"] == "income":
                if balances[key] == 0 and states[key] == 2:
                    states[key] = 1
                balances[key] += qty
            else:
                if op["fromStatus"] != states[key]:
                    sys.exit("Incorrect seed status transition")
                if op["type"] == "moving":
                    if qty != balances[key]:
                        sys.exit("Seed movement does not match stock")
                    states[key] = op["toStatus"]
                else:
                    balances[key] -= qty
                    states[key] = 1 if balances[key] else 2
            if balances[key] < 0 or op["toStatus"] != states[key]:
                sys.exit("Invalid seed operation result")
        if any((p["stock"], p["status"]) != (balances[p["id"]], states[p["id"]])
               for p in products):
            sys.exit("Seed products inconsistent with history")
        print("Seed checks passed")
    suite = unittest.defaultTestLoader.discover(str(folder), pattern="test_*.py")
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    if args.empty_db and result.wasSuccessful():
        for path in ("/products", "/operations"):
            if call("GET", path) != (200, []):
                sys.exit("Test cleanup failed")
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    sys.exit(main())
