"""Isolated local smoke test using the three existing project images."""
import os
from pathlib import Path
import secrets
import subprocess
import sys
import time
import urllib.request

ROOT = Path(__file__).resolve().parents[2]
PREFIX = "inventory-demo-" + secrets.token_hex(5)
PASSWORD = secrets.token_hex(24)
ENV = dict(os.environ, POSTGRES_PASSWORD=PASSWORD, DB_PASSWORD=PASSWORD)
URL = "http://127.0.0.1:18080"


def docker(*args, **kwargs):
    return subprocess.run(["docker", *args], cwd=ROOT, env=ENV, check=True, **kwargs)


def wait_for(check, description):
    for _ in range(90):
        try:
            if check():
                return
        except (OSError, subprocess.CalledProcessError):
            pass
        time.sleep(1)
    raise RuntimeError("Не удалось дождаться запуска " + description)


def available(url):
    with urllib.request.urlopen(url, timeout=2) as response:
        return response.status == 200 and bool(response.read())


def main():
    docker("info", stdout=subprocess.DEVNULL)
    for service in ("database", "backend", "frontend"):
        docker("build", "-t", "inventory-demo-" + service, "./" + service)
    docker("network", "create", PREFIX)
    started = []

    def start(service, *args):
        name = PREFIX + "-" + service
        docker("run", "-d", "--rm", "--name", name, "--network", PREFIX,
               "--network-alias", service + "-service", *args, "inventory-demo-" + service)
        started.append(name)

    try:
        start("database", "-e", "POSTGRES_PASSWORD")
        db = started[0]
        wait_for(lambda: docker("exec", db, "pg_isready", "-h", "127.0.0.1",
                                "-U", "postgres", stdout=subprocess.DEVNULL).returncode == 0,
                 "PostgreSQL")
        docker("exec", "-i", db, "psql", "-U", "postgres", "-v", "ON_ERROR_STOP=1",
               input=(ROOT / "backend/migrations/comments.sql").read_bytes())
        start("backend", "-e", "DB_HOST=database-service", "-e", "DB_PASSWORD",
              "-p", "127.0.0.1:18080:8080")
        wait_for(lambda: available(URL + "/api/products"), "API")
        if "--test" in sys.argv:
            subprocess.run([sys.executable, str(ROOT / "backend/tests/api_test.py"),
                            URL, "--seeded-db"], check=True,
                           env=dict(os.environ, EXPECT_COMMENTS="1"))
            return
        start("frontend", "-p", "127.0.0.1:13000:80")
        wait_for(lambda: available("http://127.0.0.1:13000/api/products"),
                 "nginx и API")
        print("Откройте http://127.0.0.1:13000/ — временная база. Ctrl+C завершает демо.", flush=True)
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        print("Завершение демонстрации")
    except Exception:
        for name in started:
            subprocess.run(["docker", "logs", "--tail", "20", name])
        raise
    finally:
        for name in reversed(started):
            subprocess.run(["docker", "stop", name])
        subprocess.run(["docker", "network", "rm", PREFIX])


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        sys.exit("Ошибка запуска. Проверьте Docker Desktop и вывод выше. " + str(error))
