# DuckID

**DuckID is the shared identity and credential broker for Duck applications.**

Its purpose is to remove repeated sign-ins from applications that integrate with it. A user authorizes a provider once; DuckID keeps the resulting credential in the operating system's credential manager and exposes it to trusted local applications through a small SDK or CLI.

DuckID does **not** bypass provider authentication, impersonate users, scrape browser cookies, or disable access controls. A remote service must explicitly support OAuth/OIDC or another supported trust integration. A website that only accepts its own login page cannot be silently signed into by DuckID.

## First working provider: GitHub

The initial implementation supports GitHub OAuth Device Flow:

1. Register a GitHub OAuth App and enable **Device Flow** in its settings.
2. Set `DUCKID_GITHUB_CLIENT_ID` on the machine.
3. Run `duckid login github` once and approve the displayed code at GitHub.
4. DuckID stores the access/refresh credentials in the OS credential manager.
5. Integrated tools use `duckid run github -- <command>` or the Python SDK. They do not ask for a GitHub password or read a token from a config file.

Choose the smallest GitHub scopes your workflow needs. The default is `read:user public_repo`; private-repository access requires an explicit scope change to `repo`.

## Install

Python 3.11 or newer:

```powershell
py -m pip install .
$env:DUCKID_GITHUB_CLIENT_ID = "YOUR_GITHUB_OAUTH_APP_CLIENT_ID"
duckid login github
duckid whoami github
```

Linux/macOS:

```sh
python3 -m pip install .
export DUCKID_GITHUB_CLIENT_ID="YOUR_GITHUB_OAUTH_APP_CLIENT_ID"
duckid login github
duckid whoami github
```

The `keyring` package uses the host's native credential store (Windows Credential Manager, macOS Keychain, or a supported Linux Secret Service backend). DuckID deliberately fails closed if no secure backend is available. It does not fall back to plaintext files, environment files, or a home-grown weak encryption scheme.

## Commands

| Command | Purpose |
|---|---|
| `duckid login github` | Authorize GitHub once and save credentials securely |
| `duckid status` | Show which supported provider credentials are present |
| `duckid whoami github` | Verify the active GitHub identity |
| `duckid run github -- <command>` | Run an integrated CLI with `GITHUB_TOKEN` and `GH_TOKEN` injected only into its process environment |
| `duckid logout github` | Remove the stored GitHub credential |

The Python SDK is intentionally small:

```python
from duckid.sdk import get_access_token

token = get_access_token("github")
# Use token in memory with the provider's official API/SDK.
```

Do not print the token, write it to logs, or persist it outside the OS credential manager. Child processes launched through `duckid run` can read the injected environment variables; only use that command with software you trust.

## Security boundaries

- Provider authorization still happens at the provider and remains revocable there.
- OAuth device codes are short-lived and are never persisted.
- Tokens are stored as one credential record in the OS credential manager; no credential database is written by DuckID.
- The CLI never prints access or refresh tokens.
- Access-token refresh is attempted when an expiring token is near expiry and a refresh token is available.
- Local applications must integrate with the SDK/CLI. DuckID does not magically sign a browser into unrelated third-party websites.
- Provider permissions are not widened by DuckID. The provider and the user's grant remain authoritative.

## Roadmap

The provider interface is designed to grow into a broader Duck identity layer: GitHub App installation access, GitLab, generic OIDC providers, and a local OIDC issuer for Duck desktop applications. A local OIDC issuer is a separate security boundary and is not claimed as implemented in this first version.

## Development

```sh
python -m pip install -e ".[test]"
python -m pytest
```

The test suite mocks provider responses and credential storage; it does not require a live GitHub account.
