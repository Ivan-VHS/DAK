from __future__ import annotations

import io
import json
from contextlib import redirect_stdout
from unittest.mock import patch

from duckid.cli import main
from duckid.vault import CredentialVault


class MemoryKeyring:
    class Backend:
        priority = 1

    class Errors:
        class PasswordDeleteError(Exception):
            pass

    errors = Errors()

    def __init__(self):
        self.values = {}

    def get_keyring(self):
        return self.Backend()

    def get_password(self, service, username):
        return self.values.get((service, username))

    def set_password(self, service, username, value):
        self.values[(service, username)] = value

    def delete_password(self, service, username):
        key = (service, username)
        if key not in self.values:
            raise self.errors.PasswordDeleteError()
        del self.values[key]


def test_cli_initializes_profile_registers_and_revokes_an_app():
    vault = CredentialVault(keyring_module=MemoryKeyring())
    output = io.StringIO()
    with patch("duckid.cli._vault", return_value=vault):
        with redirect_stdout(output):
            assert main(["init", "--name", "Ivan"]) == 0
        registration_output = io.StringIO()
        with redirect_stdout(registration_output):
            assert main(["app", "register", "--name", "Mora", "--redirect-uri", "http://127.0.0.1:43123/callback"]) == 0
        parsed = json.loads(registration_output.getvalue())
        client_id = parsed["client_id"]
        assert client_id.startswith("duck_")
        with redirect_stdout(output):
            assert main(["app", "list"]) == 0
            assert main(["app", "revoke", client_id]) == 0
        assert vault.get("duckid-profile")["display_name"] == "Ivan"
        assert vault.get("oidc-clients")["items"][0]["enabled"] is False


def test_cli_status_works_without_a_cloud_provider():
    vault = CredentialVault(keyring_module=MemoryKeyring())
    from duckid.identity_store import IdentityStore
    IdentityStore(vault).initialize("Standalone")
    output = io.StringIO()
    with patch("duckid.cli._vault", return_value=vault), redirect_stdout(output):
        assert main(["status"]) == 0
    status = json.loads(output.getvalue())
    assert status["identity_initialized"] is True
    assert status["display_name"] == "Standalone"
    assert status["github"] == "not-connected"
    assert status["external_oidc_providers"] == []


def test_cli_parser_exposes_independent_identity_and_provider_commands():
    from duckid.cli import build_parser
    parser = build_parser()
    assert parser.parse_args(["init", "--name", "Duck"]).command_name == "init"
    assert parser.parse_args(["serve"]).command_name == "serve"
    assert parser.parse_args(["provider", "list"]).provider_command == "list"
    assert parser.parse_args(["app", "revoke", "duck_client"]).app_command == "revoke"
