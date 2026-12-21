# Ivan-VHS Delivery and Operations Fabric v1

**Authority:** Ivan-VHS/DAK. **Scope:** DAK, Reaper, Pytyliki, OPlague, VentuSample and Kaskad.  
**Status:** repository implementation and deployment templates; external cloud infrastructure is not provisioned.

## Distribution topology

Each repository retains its own source, tests, build and release evidence. DAK owns canonical delivery schemas, deterministic bundle creation, the reusable publisher and channel-control workflow.

Successful CI artifacts become reproducible tar.gz bundles with normalized metadata, source provenance, a per-file inventory and SHA-256 checksums. OCI artifacts are published to `ghcr.io/ivan-vhs/<project>-delivery:<version>`. Stable artifacts are signed through Vault Transit; preview and research artifacts use keyless Sigstore and GitHub provenance attestations.

Three independent S3-compatible write endpoints receive immutable objects. Each has a public, read-only HTTPS download/CDN base mapped to its bucket. Update feeds contain only those public download bases, never private API endpoints, credentials or tokens. The publisher verifies immutable payloads by reading each copy back before writing the channel pointers.

Cross-provider channel pointer changes are sequential, not a distributed transaction. If a run is interrupted mid-update, the operator can rerun the promotion/rollback action to reconcile the mirrors.

## Per-repository capacity

| Repository | Current delivery artifact | Channels | Client boundary |
|---|---|---|---|
| DAK | x86_64 OS image, checksums and boot evidence | nightly / beta / stable | A/B policy exists; trusted native slot writer and boot confirmation remain incomplete |
| Reaper | Windows Studio/toolchain archive | nightly / beta / stable | desktop updater client not integrated |
| Pytyliki | native C11 workstation archive | nightly / beta / stable | updater and Linux package build not integrated |
| OPlague | read-only device-inspection archive | nightly / beta / stable | updater not integrated; no driver installation or device mutation |
| VentuSample | offline audio desktop archive and release manifest | nightly / beta / stable | in-app updater and sample-pack CDN client not integrated |
| Kaskad | immutable mathematical research corpus | research | explicit snapshot selection; no app updater |

DEB, RPM, AppImage, MSIX, Android APK/AAB, DPAK and VSIX are future package targets in the project profiles, not claims that those build outputs already exist. The feed server and delta generator do not imply that native application installers are integrated.

## Channels, deltas and recovery

- `nightly`: successful main-branch builds.
- `beta`: alpha, beta and release-candidate tags.
- `stable`: reviewed version tags, protected GitHub Environment, Vault Transit signing and three verified replicas.
- `research`: immutable Kaskad research snapshots.

The feed keeps an immutable document per version plus `latest.json` and `previous.json`. xdelta3 VCDIFF patches are generated against the previous verified full bundle and reconstructed for byte-for-byte validation. Clients must check the base version and patch checksum; the complete bundle remains the fallback.

The operator workflow can promote or roll back a channel to an exact retained version after validating the full target bundle on all configured mirrors.

## Vault and operations

GitHub Actions authenticates to Vault using short-lived OIDC credentials. Per-project roles are scoped to a repository and reusable workflow; Transit keys are non-exportable. No long-lived Vault token, storage credential or signing private key is committed or shipped in app binaries.

The optional loopback-only operations stack includes OpenTelemetry Collector, Prometheus, Loki and Grafana with privacy filters and local retention. Kubernetes includes a two-replica Collector deployment, PDB and CPU HPA, but expects a separately operated durable Loki backend and authenticated ingress. Traces are currently exported to the Collector debug sink only. Telemetry is disabled by default and crash reports require explicit user submission.

## External activation checklist

1. Provision three independent S3-compatible locations with private HTTPS write endpoints, scoped project credentials and public read-only CDN/download bases.
2. Enable Vault JWT, KV v2 and Transit; create repository-bound roles, non-exportable keys and scoped storage credentials.
3. Configure `VAULT_ADDR`, `VAULT_JWT_ROLE`, `DAK_VAULT_TRANSIT_KEY`, three endpoint/bucket pairs and three public download bases in each participating repository.
4. Protect `release-production` with required reviewers and tag restrictions.
5. Run mirror restore drills and verify rollback on a preview channel.
6. Deploy production Loki storage, TLS/mTLS, authenticated OTLP ingress, backups and alerts.

No cloud account, bucket, Vault role, secret, signing key, certificate, DNS record or cluster is created by these commits. Stable publishing fails closed until external prerequisites are configured and verified.
