# DuckID

**DuckID is the shared identity and credential broker for Duck applications.** See the [security model](SECURITY.md) for trust boundaries and deployment constraints.

It removes repeated sign-ins from applications that integrate with it. DuckID keeps provider credentials in the operating system's credential manager and gives trusted local applications a small SDK/CLI interface.

DuckID does **not** bypass provider authentication, impersonate users, scrape browser cookies, or disable access controls. A remote service must explicitly support OAuth/OIDC or another supported trust integration. A website that only accepts its own login page cannot be silently signed into by DuckID.

## Independent Duck identity and local app SSO

DuckID now has its own local identity authority. It is not a wrapper around GitHub:

- duckid init --name "Ivan" creates a stable local subject ID and display profile in the OS credential manager.
- Each native application receives its own public client ID and exact loopback callback registration.
- DuckID serves a local OpenID Connect discovery document, JWKS, authorization, token, userinfo and revocation endpoints on 127.0.0.1:8768.
- Native apps use Authorization Code + PKCE S256. The first sign-in opens a local approval page showing the app name and requested claims.
- ID and access tokens are signed with an Ed25519 key held in the OS credential manager. Access tokens are short-lived (10 minutes); refresh tokens are opaque, stored by hash in the OS vault and rotated on use (30 days).
- The native SDK starts the loopback issuer on demand. Apps do not need to manage a separate service process or implement refresh-token rotation.

Create the local identity once:

~~~powershell
py -3.11 -m duckid.cli init --name "Ivan"
py -3.11 -m duckid.cli status
~~~

Register a native app with its exact callback address:

~~~powershell
py -3.11 -m duckid.cli app register --name Mora --redirect-uri http://127.0.0.1:43123/callback --scope openid profile offline_access
~~~

DuckID prints a client_id (it is not a secret). Store it in the app's normal configuration. First sign-in can be tested from the CLI:

~~~powershell
py -3.11 -m duckid.cli app login YOUR_DUCK_CLIENT_ID
~~~

A trusted native app can use the shared SDK:

~~~python
from duckid.sdk import get_local_access_token

token = get_local_access_token(
    "YOUR_DUCK_CLIENT_ID",
    "http://127.0.0.1:43123/callback",
)
# Keep the token in memory. Never print or persist it.
~~~

The first call starts DuckID if needed and requests local user approval. The `offline_access` scope explicitly asks DuckID for a rotating refresh session valid for up to 30 days. Omit that scope when the app should receive only a short-lived access token and request approval again later. Later calls reuse an approved OS-vault session and rotate the refresh token silently. Revoke an app and its stored refresh grants with:

~~~powershell
py -3.11 -m duckid.cli app list
py -3.11 -m duckid.cli app revoke YOUR_DUCK_CLIENT_ID
~~~

Run the authority manually for diagnostics or a desktop session manager:

~~~powershell
py -3.11 -m duckid.cli serve
~~~

The issuer binds only to loopback. Do not expose port 8768 through a firewall rule, reverse proxy, LAN binding, or tunnel. The local profile is a Duck application identity, not a Windows/Linux account, PAM login, device-unlock credential or public identity provider. Approval relies on the currently logged-in local desktop session; another process running as the same OS user may also be able to access that session.

## External OIDC federation

DuckID can connect to any external OpenID Connect provider that supports authorization code flow and PKCE S256. Provider discovery and all issuer, audience, nonce and signing-key checks are validated before a session is accepted. External client IDs and optional client secrets are kept in the OS credential manager; secrets are entered through a hidden terminal prompt, not a command-line argument.

For example, after registering a native OAuth/OIDC app with the provider and adding the exact callback http://127.0.0.1:8769/callback to its allowed redirect list:

~~~powershell
py -3.11 -m duckid.cli provider add gitlab --issuer https://gitlab.com --client-id YOUR_GITLAB_CLIENT_ID --redirect-uri http://127.0.0.1:8769/callback --scope openid profile email offline_access

py -3.11 -m duckid.cli login gitlab
py -3.11 -m duckid.cli whoami gitlab
~~~

Google, Microsoft Entra and self-hosted Keycloak/Authentik/Dex deployments use the same provider command with their own issuer URL and client configuration. The provider's own administrator must register DuckID's callback and grant the required scopes; DuckID does not bypass that setup.

Applications can request an external provider token through the shared SDK:

~~~python
from duckid.sdk import get_access_token

token = get_access_token("gitlab")
~~~

## GitHub: no interactive login for routine automation

The preferred mode is a **GitHub App installation**. Install the App once on the account and select only the repositories it needs. DuckID then signs short-lived app JWTs, exchanges them for installation access tokens, caches the tokens in the OS credential manager, and renews them automatically. Normal CLI and SDK use does not require a GitHub user login.

### One-command setup

From the repository root, install DuckID and run the local setup wizard:

~~~powershell
py -3.11 -m pip install ./projects/duckid
py -3.11 -m duckid.cli bootstrap github-app
~~~

On Linux/macOS:

~~~sh
python3.11 -m pip install ./projects/duckid
python3.11 -m duckid.cli bootstrap github-app
~~~

The wizard opens GitHub's App Manifest flow, asks you to approve the requested permissions, and lets you choose the repositories for installation. It exchanges the one-time registration code locally and stores the generated private key and installation ID directly in the OS credential manager. The key is not written to the repository or printed in the terminal.

The wizard binds its callback server only to `127.0.0.1`, validates a random one-time state value, disables webhooks, and stops after the installation callback. Do not forward the local callback port to another machine.

The App requests repository access for contents, pull requests, issues, workflows, and read-only Actions/check/status metadata. GitHub still displays and controls the exact requested permissions; you may adjust them before creating the App. Install it only on repositories it should control.

After setup:

~~~powershell
py -3.11 -m duckid.cli status
py -3.11 -m duckid.cli whoami github
git config --global --replace-all credential.helper "!py -3.11 -m duckid.git_credential"
~~~

The manual `duckid configure github-app` command remains available for existing GitHub Apps and managed deployments.

After setup, every `duckid run github -- <command>` and `get_access_token("github")` call uses the GitHub App installation identity by default. Installation tokens expire after one hour and are renewed on demand. GitHub documents the one-hour token lifetime and the App JWT's maximum ten-minute lifetime. [Installation token docs](https://docs.github.com/en/apps/creating-github-apps/authenticating-with-a-github-app/generating-an-installation-access-token-for-a-github-app) · [JWT docs](https://docs.github.com/en/apps/creating-github-apps/authenticating-with-a-github-app/obtaining-a-json-web-token-jwt-for-a-github-app).

### Use DuckID for ordinary Git HTTPS operations

After installing the package, configure Git once:

```sh
git config --global --replace-all credential.helper duckid
```

Git will invoke the DuckID helper for HTTPS requests to `github.com`. On Windows use:

~~~powershell
git config --global --replace-all credential.helper "!py -3.11 -m duckid.git_credential"
~~~

On Linux/macOS:

~~~sh
git config --global --replace-all credential.helper "!python3.11 -m duckid.git_credential"
~~~

The helper supplies the short-lived installation token through Git's standard credential pipe, and ignores `store` / `erase` calls so Git does not persist the token itself. This helper intentionally does not handle SSH remotes or GitHub Enterprise hosts.

To restore your previous credential helper, remove the DuckID setting and configure your preferred helper again.

## Optional: act as the human GitHub user

Some workflows need actions attributed to a user rather than an App installation. For those, DuckID also supports GitHub OAuth Device Flow:

1. Register a GitHub OAuth App and enable Device Flow.
2. Set DUCKID_GITHUB_CLIENT_ID on the machine.
3. Run duckid login github once and approve the displayed code at GitHub.

The default OAuth scopes are read:user public_repo; private-repository access requires an explicit scope change to repo. App installation mode takes precedence whenever it is configured.

## Commands

| Command | Purpose |
|---|---|
| duckid init --name ... | Create the independent local Duck identity |
| duckid app register/list/login/revoke ... | Register and manage native Duck applications |
| duckid serve | Run the loopback-only local OIDC authority |
| duckid provider add/list/remove ... | Configure external OIDC providers |
| duckid login <provider> | Approve and connect a configured provider |
| duckid configure github-app ... | Import GitHub App identity and private key into the OS credential manager |
| duckid login github | Optional user-attributed OAuth connection |
| duckid status | Show the active GitHub connection mode |
| duckid whoami github | Show the GitHub user or App installation identity |
| duckid run github -- <command> | Run an integrated CLI with GITHUB_TOKEN and GH_TOKEN injected only into its process environment |
| duckid logout github | Remove local App/OAuth credentials and cached installation token |

The Python SDK is intentionally small:

~~~python
from duckid.sdk import get_access_token, get_local_access_token

# Local Duck profile for a native Duck app:
local_token = get_local_access_token("YOUR_DUCK_CLIENT_ID", "http://127.0.0.1:43123/callback")

# External federated identity:
token = get_access_token("gitlab")
# Use token in memory with the provider's official API/SDK.
~~~

Do not print the token, write it to logs, or persist it outside the OS credential manager. Child processes launched through duckid run can read injected environment variables; only use that command with software you trust.

## Secret storage and supported systems

The keyring package uses the host's native credential store (Windows Credential Manager, macOS Keychain, Linux Secret Service or KWallet). DuckID explicitly checks the backend class and refuses file-based/plaintext keyrings even if a third-party backend reports a positive priority. It deliberately fails closed if no supported system backend is available. It does not fall back to plaintext files, environment files, or a home-grown weak encryption scheme.

## Security boundaries

- GitHub still controls App installation, repository selection, permissions, and revocation.
- App installation tokens are short-lived; the long-lived private key stays in the OS credential manager.
- OAuth device codes are short-lived and are never persisted.
- Tokens and private keys are never written to a DuckID credential file.
- Local applications must register and integrate with the SDK or standard loopback OIDC endpoints. DuckID does not magically sign a browser into unrelated third-party websites.
- The local browser approval screen trusts the logged-in OS desktop session; it is not a biometric or OS-login challenge.
- The local signing private key and refresh tokens remain in the OS credential manager; no plaintext credential database is created.
- External providers still control their client registrations, consent, scopes, token lifetime and revocation.
- Provider permissions are not widened by DuckID. The provider and the App installation remain authoritative.

## Current boundaries and next work

The local issuer is loopback-only and intended for trusted native applications on one logged-in OS account. It is not a public multi-tenant identity service, does not replace OS account authentication, and does not remove the user's consent or provider authorization. The local issuer currently supports openid and profile; it does not claim complete conformance with every optional OpenID Connect feature. External federation accepts standard OIDC providers with PKCE S256. GitHub App/OAuth remains a separate provider adapter.

Next steps include OS-native unlock confirmation (Windows Hello / macOS LocalAuthentication / Linux PAM integration), richer app consent policies, hardware-backed signing-key storage, and provider-specific permission templates.

## Development

~~~sh
python -m pip install -e ".[test]"
python -m pytest
~~~

The test suite mocks provider responses and credential storage; it does not require a live GitHub account.
