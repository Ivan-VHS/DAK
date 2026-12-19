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

    def test_native_apps_receive_token_in_memory(self) -> None:
        with patch.object(identity, "_load_sdk", return_value=lambda provider: "short-lived-token"):
            token = identity.get_access_token("github")

        self.assertEqual(token, "short-lived-token")

    def test_empty_token_is_rejected(self) -> None:
        with patch.object(identity, "_load_sdk", return_value=lambda provider: ""):
            with self.assertRaises(identity.ServiceError):
                identity.get_access_token("github")

    def test_duckos_cli_routes_identity_commands_to_duckid(self) -> None:
        calls = []
        with patch.object(identity, "_load_cli", return_value=lambda args: calls.append(args) or 0):
            result = cli_main(["identity", "whoami", "github"])

        self.assertEqual(result, 0)
        self.assertEqual(calls, [["whoami", "github"]])
