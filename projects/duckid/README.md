# DuckID

**DuckID is the shared identity and credential broker for Duck applications.**

It removes repeated sign-ins from applications that integrate with it. DuckID keeps provider credentials in the operating system's credential manager and gives trusted local applications a small SDK/CLI interface.

DuckID does **not** bypass provider authentication, impersonate users, scrape browser cookies, or disable access controls. A remote service must explicitly support OAuth/OIDC or another supported trust integration. A website that only accepts its own login page cannot be silently signed into by DuckID.

## GitHub: no interactive login for routine automation

The preferred mode is a **GitHub App installation**. Install the App once on the account and select only the repositories it needs. DuckID then signs short-lived app JWTs, exchanges them for installation access tokens, caches the tokens in the OS credential manager, and renews them automatically. Normal CLI and SDK use does not require a GitHub user login.

### One-time setup

1. Create a GitHub App and enable only the permissions your automation needs. Start with read-only permissions; add Contents: write, Pull requests: write, or Issues: write only when required.
2. Install it on the specific repositories it should control, not every repository by default.
3. Generate a private key for the App and note the App ID and installation ID.
4. On the Duck machine, run:

~~~powershell
py -m pip install .
duckid configure github-app --app-id 123456 --installation-id 789012 --private-key-file "$HOME\Downloads\duckid-app.private-key.pem"
duckid status
duckid whoami github
~~~

Linux/macOS:

~~~sh
python3 -m pip install .
duckid configure github-app --app-id 123456 --installation-id 789012 --private-key-file "$HOME/Downloads/duckid-app.private-key.pem"
duckid status
duckid whoami github
~~~

The private key is read once and copied into the OS credential manager. DuckID does not keep a private-key file in the project or repository; protect and remove the import copy according to your key-management policy.

After setup, every `duckid run github -- <command>` and `get_access_token("github")` call uses the GitHub App installation identity by default. Installation tokens expire after one hour and are renewed on demand. GitHub documents the one-hour token lifetime and the App JWT's maximum ten-minute lifetime. [Installation token docs](https://docs.github.com/en/apps/creating-github-apps/authenticating-with-a-github-app/generating-an-installation-access-token-for-a-github-app) · [JWT docs](https://docs.github.com/en/apps/creating-github-apps/authenticating-with-a-github-app/obtaining-a-json-web-token-jwt-for-a-github-app).

### Use DuckID for ordinary Git HTTPS operations

After installing the package, configure Git once:

```sh
git config --global --replace-all credential.helper duckid
```

Git will invoke `git-credential-duckid` for HTTPS requests to `github.com`. The helper supplies the short-lived installation token through Git's standard credential pipe, and ignores `store`/ `erase` calls so Git does not persist the token itself. This helper intentionally does not handle SSH remotes or GitHub Enterprise hosts.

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
| duckid configure github-app ... | Import GitHub App identity and private key into the OS credential manager |
| duckid login github | Optional user-attributed OAuth connection |
| duckid status | Show the active GitHub connection mode |
| duckid whoami github | Show the GitHub user or App installation identity |
| duckid run github -- <command> | Run an integrated CLI with GITHUB_TOKEN and GH_TOKEN injected only into its process environment |
| duckid logout github | Remove local App/OAuth credentials and cached installation token |

The Python SDK is intentionally small:

~~~python
from duckid.sdk import get_access_token

token = get_access_token("github")
# Use token in memory with the provider's official API/SDK.
~~~

Do not print the token, write it to logs, or persist it outside the OS credential manager. Child processes launched through duckid run can read injected environment variables; only use that command with software you trust.

## Secret storage and supported systems

The keyring package uses the host's native credential store (Windows Credential Manager, macOS Keychain, or a supported Linux Secret Service backend). DuckID deliberately fails closed if no secure backend is available. It does not fall back to plaintext files, environment files, or a home-grown weak encryption scheme.

## Security boundaries

- GitHub still controls App installation, repository selection, permissions, and revocation.
- App installation tokens are short-lived; the long-lived private key stays in the OS credential manager.
- OAuth device codes are short-lived and are never persisted.
- Tokens and private keys are never written to a DuckID credential file.
- Local applications must integrate with the SDK/CLI. DuckID does not magically sign a browser into unrelated third-party websites.
- Provider permissions are not widened by DuckID. The provider and the App installation remain authoritative.

## Roadmap

The provider interface is designed to grow into a broader Duck identity layer: GitLab, generic OIDC providers, and a local OIDC issuer for Duck desktop applications. A local OIDC issuer is a separate security boundary and is not claimed as implemented in this first version.

## Development

~~~sh
python -m pip install -e ".[test]"
python -m pytest
~~~

The test suite mocks provider responses and credential storage; it does not require a live GitHub account.
