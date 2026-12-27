from __future__ import annotations

import json
import tempfile
import threading
import unittest
from pathlib import Path
from urllib.error import HTTPError
from urllib.request import Request, urlopen

from oplague.lang.web import compile_web_source, create_web_server


SOURCE = r'''oplague 2;

application "hello-web" {
    server {
        bind "127.0.0.1";
        port 8080;
        max_request_bytes 1048576;
        public false;
    }

    static "/assets" from "public/assets";

    route GET "/" {
        text "OPL Web is alive" status 200;
    }

    route GET "/api/health" {
        json "{\"ok\":true,\"language\":\"OPL\"}" status 200;
    }

    route GET "/api/hello/:name" {
        json "{\"hello\":\"{{param.name}}\",\"source\":\"{{query.from}}\"}" status 200;
    }

    route POST "/api/echo" {
        echo json status 200;
    }
}
'''


class OplWebLanguageTests(unittest.TestCase):
    def test_compiles_fullstack_preview_program(self) -> None:
        program = compile_web_source(SOURCE)
        self.assertEqual(program.version, 2)
        self.assertEqual(program.name, "hello-web")
        self.assertEqual(program.server.host, "127.0.0.1")
        self.assertEqual(len(program.routes), 4)
        self.assertEqual(program.static_mounts[0].prefix, "/assets")

    def test_rejects_non_loopback_without_explicit_public_opt_in(self) -> None:
        source = SOURCE.replace('bind "127.0.0.1";', 'bind "0.0.0.0";')
        with self.assertRaisesRegex(ValueError, "OPL-W115"):
            compile_web_source(source)

    def test_rejects_invalid_json_and_duplicate_routes(self) -> None:
        invalid_json = SOURCE.replace(r'\"language\":\"OPL\"', r'\"ok\":false')
        with self.assertRaisesRegex(ValueError, "OPL-W013"):
            compile_web_source(invalid_json)
        duplicate = SOURCE.replace(
            'route POST "/api/echo" {\n        echo json status 200;\n    }',
            'route GET "/api/health" {\n        text "duplicate" status 200;\n    }',
        )
        with self.assertRaisesRegex(ValueError, "OPL-W110"):
            compile_web_source(duplicate)

    def test_rejects_ambiguous_routes_duplicate_parameters_and_root_static_mount(self) -> None:
        ambiguous = SOURCE.replace(
            'route POST "/api/echo" {\n        echo json status 200;\n    }',
            'route GET "/api/:name" {\n        text "dynamic" status 200;\n    }',
        )
        with self.assertRaisesRegex(ValueError, "OPL-W110"):
            compile_web_source(ambiguous)
        duplicate_parameter = SOURCE.replace("/api/hello/:name", "/api/:name/:name")
        with self.assertRaisesRegex(ValueError, "OPL-W126"):
            compile_web_source(duplicate_parameter)
        root_mount = SOURCE.replace('static "/assets" from "public/assets";', 'static "/" from "public/assets";')
        with self.assertRaisesRegex(ValueError, "OPL-W118"):
            compile_web_source(root_mount)

    def test_rejects_path_traversal_and_unsafe_redirect(self) -> None:
        traversal = SOURCE.replace('static "/assets" from "public/assets";', 'static "/assets" from "../outside";')
        with self.assertRaisesRegex(ValueError, "OPL-W021"):
            compile_web_source(traversal)
        redirect = SOURCE.replace('text "OPL Web is alive" status 200;', 'redirect 302 "https://example.com";')
        with self.assertRaisesRegex(ValueError, "OPL-W122"):
            compile_web_source(redirect)

    def test_http_routes_json_echo_and_static_files(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "public" / "assets").mkdir(parents=True)
            (root / "public" / "assets" / "app.css").write_text("body { color: black; }", encoding="utf-8")
            program = compile_web_source(SOURCE)
            server = create_web_server(program, root, port=0)
            thread = threading.Thread(target=server.serve_forever, daemon=True)
            thread.start()
            base = f"http://127.0.0.1:{server.server_address[1]}"
            try:
                with urlopen(base + "/") as response:
                    self.assertEqual(response.status, 200)
                    self.assertEqual(response.read().decode(), "OPL Web is alive")
                    self.assertEqual(response.headers["X-Content-Type-Options"], "nosniff")

                with urlopen(base + "/api/health") as response:
                    data = json.loads(response.read())
                    self.assertEqual(data, {"ok": True, "language": "OPL"})

                with urlopen(base + "/api/hello/Mora?from=OPL") as response:
                    data = json.loads(response.read())
                    self.assertEqual(data["hello"], "Mora")
                    self.assertEqual(data["source"], "OPL")

                request = Request(
                    base + "/api/echo",
                    data=b'{"project":"OPlague","ready":true}',
                    headers={"Content-Type": "application/json"},
                    method="POST",
                )
                with urlopen(request) as response:
                    self.assertEqual(json.loads(response.read()), {"project": "OPlague", "ready": True})

                with urlopen(base + "/assets/app.css") as response:
                    self.assertIn("text/css", response.headers["Content-Type"])
                    self.assertIn("color: black", response.read().decode())

                with self.assertRaises(HTTPError) as missing:
                    urlopen(base + "/not-found")
                self.assertEqual(missing.exception.code, 404)
            finally:
                server.shutdown()
                server.server_close()
                thread.join(timeout=2)

    def test_request_size_is_bounded(self) -> None:
        source = SOURCE.replace("max_request_bytes 1048576;", "max_request_bytes 1024;")
        program = compile_web_source(source)
        with tempfile.TemporaryDirectory() as directory:
            server = create_web_server(program, directory, port=0)
            thread = threading.Thread(target=server.serve_forever, daemon=True)
            thread.start()
            try:
                request = Request(
                    f"http://127.0.0.1:{server.server_address[1]}/api/echo",
                    data=b"x" * 2048,
                    headers={"Content-Type": "application/json"},
                    method="POST",
                )
                with self.assertRaises(HTTPError) as too_large:
                    urlopen(request)
                self.assertEqual(too_large.exception.code, 413)
            finally:
                server.shutdown()
                server.server_close()
                thread.join(timeout=2)


if __name__ == "__main__":
    unittest.main()
