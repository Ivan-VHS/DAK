from __future__ import annotations

import unittest
from unittest.mock import patch

from duckos_services import identity
from duckos_services.cli import main as cli_main


class IdentityAdapterTests(unittest.TestCase):
    def test_dispatch_defaults_to_status(self) -> None:
        calls = []
        with patch.object(identity, "_load_cli", return_value=lambda args: calls.append(args) or 0):
            result = identity.dispatch([])
        self.assertEqual(result, 0)
        self.assertEqual(calls, [["status"]])

    def test_dispatch_forwards_subcommands_without_rewriting_them(self) -> None:
        calls = []
        arguments = ["configure", "github-app", "--app-id", "42", "--installation-id", "9"]
        with patch.object(identity, "_load_cli", return_value=lambda args: calls.append(args) or 3):
            result = identity.dispatch(arguments)
        self.assertEqual(result, 3)
        self.assertEqual(calls, [arguments])

    def test_native_apps_receive_provider_token_in_memory(self) -> None:
        with patch.object(identity, "_load_sdk", return_value=lambda provider: "short-lived-token"):
            token = identity.get_access_token("github")
        self.assertEqual(token, "short-lived-token")

    def test_native_apps_receive_local_duck_identity_in_memory(self) -> None:
        calls = []
        with patch.object(identity, "_load_local_sdk", return_value=lambda client_id, uri, **kwargs: calls.append((client_id, uri, kwargs)) or "local-token"):
            token = identity.get_local_access_token("duck_client", "http://127.0.0.1:43123/callback")
        self.assertEqual(token, "local-token")
        self.assertEqual(calls[0][0], "duck_client")
        self.assertEqual(calls[0][1], "http://127.0.0.1:43123/callback")

    def test_empty_token_is_rejected(self) -> None:
        with patch.object(identity, "_load_sdk", return_value=lambda provider: ""):
            with self.assertRaises(identity.ServiceError):
                identity.get_access_token("github")

    def test_empty_local_token_is_rejected(self) -> None:
        with patch.object(identity, "_load_local_sdk", return_value=lambda *_args, **_kwargs: ""):
            with self.assertRaises(identity.ServiceError):
                identity.get_local_access_token("duck_client", "http://127.0.0.1:43123/callback")

    def test_duckos_cli_routes_identity_commands_to_duckid(self) -> None:
        calls = []
        with patch.object(identity, "_load_cli", return_value=lambda args: calls.append(args) or 0):
            result = cli_main(["identity", "whoami", "github"])
        self.assertEqual(result, 0)
        self.assertEqual(calls, [["whoami", "github"]])


if __name__ == "__main__":
    unittest.main()
