import json

from duckid.vault import CredentialVault


class FakeKeyring:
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


def test_vault_round_trips_credentials_without_file_storage():
    backend = FakeKeyring()
    vault = CredentialVault(keyring_module=backend)
    credential = {"access_token": "secret", "refresh_token": "refresh"}

    vault.put("github", credential)

    assert json.loads(backend.values[("DuckID", "github")]) == credential
    assert vault.get("github") == credential
    assert vault.delete("github") is True
    assert vault.get("github") is None


def test_delete_missing_credential_is_idempotent():
    vault = CredentialVault(keyring_module=FakeKeyring())

    assert vault.delete("github") is False
