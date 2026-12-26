#!/usr/bin/env python3
# Loopback HTTP or HTTPS server for URL-import tests.
import os
import ssl
import sys
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "url-fixtures")


def fixture(name):
    path = os.path.join(ROOT, name)
    if os.path.isfile(path):
        with open(path, "rb") as fh:
            return fh.read()
    return None


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.0"

    def do_GET(self):
        path = self.path.split("?", 1)[0]
        if path == "/hang":
            time.sleep(60)
            return
        if path == "/big.ally":
            self.send_bytes(200, b"a" * 1048577)
            return
        if path in ("/missing.ally", "/gone.ally"):
            self.send_bytes(404, b"no")
            return
        if path == "/redir-dep":
            self.send_redirect("/redir/mod.ally")
            return
        if path == "/to-file":
            self.send_redirect("file:///tmp/local.ally")
            return
        if path == "/to-http":
            self.send_redirect("http://127.0.0.1:18780/add.ally")
            return
        if path.startswith("/leaf") and path.endswith(".ally"):
            self.send_bytes(200, b"fun n { return 1 }\nexport {n}\n")
            return
        if path.startswith("/wide/"):
            n = path[len("/wide/") :].removesuffix(".ally")
            if n.isdigit() and 0 <= int(n) <= 40:
                n = int(n)
                body = "fun n { return 40 }\nexport {n}\n" if n == 40 else f"import './{n + 1}.ally' as {{n}}\nexport {{n}}\n"
                self.send_bytes(200, body.encode())
                return
        if path.startswith("/deep/"):
            n = path[len("/deep/") :].removesuffix(".ally")
            if n.isdigit() and 0 <= int(n) <= 20:
                n = int(n)
                body = "fun n { return 20 }\nexport {n}\n" if n == 20 else f"import './{n + 1}.ally' as {{n}}\nexport {{n}}\n"
                self.send_bytes(200, body.encode())
                return
        body = fixture(path[1:]) if path != "/" else None
        if body is None:
            self.send_bytes(404, b"no")
            return
        self.send_bytes(200, body)

    def send_bytes(self, status, body):
        self.send_response(status)
        self.send_header("Content-Type", "text/plain; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def send_redirect(self, location):
        self.send_response(302)
        self.send_header("Location", location)
        self.end_headers()

    def log_message(self, *_args):
        return


def main():
    port = int(sys.argv[1])
    httpd = ThreadingHTTPServer(("127.0.0.1", port), Handler)
    if len(sys.argv) > 2:
        ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        ctx.load_cert_chain(sys.argv[2], sys.argv[3])
        httpd.socket = ctx.wrap_socket(httpd.socket, server_side=True)
        httpd.socket.settimeout(None)
    httpd.serve_forever()


if __name__ == "__main__":
    main()
