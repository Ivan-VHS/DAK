# Vault-backed delivery credentials and signing

Only configuration templates live here. No Vault URL, access token, object-store credential, signing key material or certificate is committed.

Enable JWT auth at `auth/jwt` with issuer `https://token.actions.githubusercontent.com`, KV v2 at `secret/`, and Transit at `transit/`. Set the OIDC audience to `vault`.

Create non-exportable ECDSA P-256 Transit keys for `dak`, `reaper`, `pytyliki`, `oplague`, `ventusample` and `kaskad`. Apply the per-project HCL policy and JWT role JSON in this directory. Each role is bound to one repository and the central DAK reusable workflow. DAK channel control has its own operator role. Keep Vault-issued credentials short-lived; Transit private keys never leave Vault.

Store one project-scoped S3 publisher identity in `secret/data/delivery/<project>`. Its provider-side permissions must be limited to that project's artifact/feed prefixes across the three buckets. Never use account-owner or administrator keys. For example:

```sh
vault kv put secret/delivery/dak s3_access_key_id="<scoped-access-key>" s3_secret_access_key="<scoped-secret-key>"
```

Repeat with separate credentials for each project. The publisher retrieves them through GitHub OIDC at job runtime.

Configure each repository with non-secret GitHub variables:
- `VAULT_ADDR`, `VAULT_JWT_ROLE`, `DAK_VAULT_TRANSIT_KEY`.
- `DAK_S3_ENDPOINT_1..3` and `DAK_S3_BUCKET_1..3` for private HTTPS write APIs.
- `DAK_S3_PUBLIC_BASE_1..3` for public, read-only HTTPS CDN/download prefixes mapped to those buckets. Feeds expose the public bases only.

Configure `release-production` with required reviewers and tag restrictions. Stable publishing is blocked until Vault and the three write replicas are configured. Rotate provider credentials by updating Vault before revoking old keys. Rotate Transit keys through a versioned trust-metadata migration and retain public verification keys for historical releases.
