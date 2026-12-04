# Vault-backed signing and delivery credentials

Only configuration templates live here. No Vault address, access token, object-store credential, private key or certificate is committed.

## Vault engines and keys

Enable JWT auth at `auth/jwt` with issuer `https://token.actions.githubusercontent.com`, KV v2 at `secret/`, and Transit at `transit/`. Set OIDC audience to `vault`.

Create non-exportable ECDSA P-256 Transit keys: `ivan-vhs-delivery-dak`, `ivan-vhs-delivery-reaper`, `ivan-vhs-delivery-pytyliki`, `ivan-vhs-delivery-oplague`, `ivan-vhs-delivery-ventusample`, `ivan-vhs-delivery-kaskad`. Apply each matching policy and JWT role file. Every role is bound to one GitHub repository and the central DAK reusable workflow; Kaskad accepts only its `kaskad-v*` tags. The DAK channel-control workflow has a separate role.

Example administrator bootstrap:

```sh
vault auth enable jwt
vault write auth/jwt/config oidc_discovery_url="https://token.actions.githubusercontent.com" bound_issuer="https://token.actions.githubusercontent.com"
vault secrets enable -path=transit transit
vault secrets enable -path=secret kv-v2
for project in dak reaper pytyliki oplague ventusample kaskad; do
  vault write -f "transit/keys/ivan-vhs-delivery-$project" type=ecdsa-p256 exportable=false allow_plaintext_backup=false
  vault policy write "delivery-$project" "ops/vault/policies/delivery-$project.hcl"
  vault write "auth/jwt/role/gha-delivery-$project" @"ops/vault/roles/gha-delivery-$project.json"
done
vault policy write delivery-dak-ops ops/vault/policies/delivery-dak-ops.hcl
vault write auth/jwt/role/gha-delivery-dak-ops @ops/vault/roles/gha-delivery-dak-ops.json
```

Store scoped S3 credentials in the corresponding KV path:

```sh
vault kv put secret/delivery/dak s3_access_key_id="<scoped-access-key>" s3_secret_access_key="<scoped-secret-key>"
```

Repeat for each project with a distinct access key. The provider-side policy must limit that key to only `artifacts/<project>/*` and `feeds/<project>/*` in the three buckets. Never use an administrator credential. Keep private key bytes inside Transit.

## GitHub repository variables

Set in each of the six repositories:

- `VAULT_ADDR`, `VAULT_JWT_ROLE`, `DAK_VAULT_TRANSIT_KEY`.
- `DAK_S3_ENDPOINT_1`, `DAK_S3_BUCKET_1` through replica 3; endpoints must be distinct HTTPS locations.
- Configure a `release-production` Environment with required reviewers and branch/tag restrictions.

Only endpoint, bucket and role names belong in GitHub variables. Short-lived Vault tokens and S3 credentials are obtained at job runtime using GitHub OIDC. Stable publication fails closed without Vault and all three replicas.

Vault PKI may issue certificates for separately deployed authenticated feed/API ingress. It is not used to inject TLS private keys into client applications.
