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


def test_vault_preflight_accepts_a_secure_backend():
    vault = CredentialVault(keyring_module=FakeKeyring())

    vault.check_available()


def test_vault_round_trips_credentials_without_file_storage():
    backend = FakeKeyring()
    vault = CredentialVault(keyring_module=backend)
    credential = {"access_token": "secret", "refresh_token": "refresh"}

    vault.put("github", credential)

    assert json.loads(backend.values[("DuckID", "github")]) == credential
    assert vault.get("github") == credential
    assert vault.delete("github") is True
    assert vault.get("github") is None


def test_vault_can_store_app_configuration_without_a_user_token():
    backend = FakeKeyring()
    vault = CredentialVault(keyring_module=backend)
    config = {
        "app_id": "123",
        "installation_id": "456",
        "private_key": "test-private-key",
    }

    vault.put("github-app", config)

    assert vault.get("github-app") == config


def test_delete_missing_credential_is_idempotent():
    vault = CredentialVault(keyring_module=FakeKeyring())

    assert vault.delete("github") is False


def test_vault_accepts_native_os_keyrings_and_rejects_file_backends():
    class WindowsCredentialManager:
        __module__ = "keyring.backends.Windows"
        priority = 1

    class FileCredentialStore:
        __module__ = "keyring.backends.file"
        priority = 1

    assert CredentialVault._is_native_secure_backend(WindowsCredentialManager())
    assert not CredentialVault._is_native_secure_backend(FileCredentialStore())
