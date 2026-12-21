# DuckID security model

## Purpose

DuckID is a host-side identity authority and credential broker for trusted Duck applications. It provides:

- A local profile with a stable opaque subject identifier.
- Per-application registration and revocation.
- A loopback-only OpenID Connect issuer for native applications.
- Authorization Code + PKCE S256, Ed25519-signed tokens, short-lived access tokens and optional rotating refresh tokens.
- External OpenID Connect federation.
- Provider credential storage and Git credential-helper integration.

DuckID is not a kernel authentication mechanism, public multi-tenant identity service, PAM replacement, operating-system login manager, biometric authenticator, or passwordless unlock mechanism.

## Trust boundaries

### Local issuer

The local issuer binds only to `127.0.0.1`. It uses HTTP only because the issuer is restricted to numeric loopback. Do not publish the port through a firewall, tunnel, reverse proxy, port forward, LAN interface or container port mapping.

Native application callback URLs are restricted to exact HTTP loopback addresses on `127.0.0.1` with an explicit unprivileged port. Arbitrary hosts, credentials, query strings, fragments and redirect URI substitution are rejected.

The first local app authorization is explicitly approved by the user in a local browser page. The approval page trusts the active operating-system desktop session. It is not a second authentication factor: another process running as the same OS user may also be able to interact with that session.

### Tokens

- Local access tokens are Ed25519-signed and expire after ten minutes.
- The signing private key is stored in the OS credential manager. Public verification material is exposed through JWKS.
- Refresh tokens are opaque, stored by hash in the OS credential manager, expire after thirty days, and rotate on every successful use.
- Persistent refresh access is issued only when the application explicitly requests `offline_access` and the user approves it.
- Authorization codes are short-lived, single-use, and bound to PKCE S256.
- Revoking an app disables its client registration and removes its saved local session and refresh grants.
- Access-token revocations are persisted for the remaining token lifetime.

Applications should validate access tokens against DuckID's issuer/JWKS and use the local UserInfo endpoint when they need current revocation state. A resource that validates a JWT offline cannot learn about a very recent revocation until it consults DuckID or the token expires.

### Credential storage

DuckID accepts only native OS credential backends:

- Windows Credential Manager.
- macOS Keychain.
- Linux Secret Service or KWallet.

File-based and plaintext keyrings are refused. There is no plaintext JSON, environment-file, repository, or home-grown encrypted-file fallback. If the OS credential manager is unavailable, operations requiring secret storage fail closed.

The OS credential manager is the security boundary for a logged-in user. Malware running with the same user privileges may be able to request or use credentials through the same OS session. DuckID does not claim to protect secrets from a fully compromised user account.

### External OIDC

External OIDC issuers must use HTTPS, except explicitly local loopback development endpoints. DuckID checks discovery issuer matching, endpoint transport, PKCE S256 support, signing algorithm, signature, issuer, audience and nonce. External client secrets and tokens are kept in the OS credential manager.

Third-party providers still control their own application registration, consent pages, scopes, authentication requirements, session policy and revocation. DuckID does not bypass those controls.

## Recommended deployment

Use the local issuer only for native applications running under one logged-in OS account. Keep its callback services bound to loopback, request only the scopes each application needs, omit `offline_access` unless silent session renewal is required, keep provider permissions narrow, and revoke unused application registrations.

For production-grade use across multiple OS users or remote devices, add a separate authenticated service boundary, TLS, protected signing keys (TPM/Secure Enclave/HSM), administrator-managed client policy, auditable consent history, rate limiting, and formal OpenID Connect conformance testing before exposing any issuer beyond loopback.
