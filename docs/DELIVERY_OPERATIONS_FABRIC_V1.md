# Ivan-VHS Delivery and Operations Fabric v1

**Authority:** Ivan-VHS/DAK  
**Scope:** DAK, Reaper, Pytyliki, OPlague, VentuSample and Kaskad  
**Status:** repository implementation and deployment templates; external provisioning remains pending.

## 1. Architecture

Each repository retains its own build, tests, release provenance and domain ownership. DAK owns shared delivery contracts and the reusable publisher. Successful build artifacts are wrapped into a deterministic bundle, SHA-256 inventoried, pushed to an OCI repository and attested. When Vault and three S3-compatible replicas are configured, the same immutable bundle is copied to each location and read back before channel pointers move.

- OCI: `ghcr.io/ivan-vhs/<project>-delivery:<version>`.
- S3 replicas: three independent HTTPS endpoints, versioned immutable objects.
- Feeds: `feeds/<project>/<channel>/latest.json`, `previous.json`, immutable `<version>.json`.
- Evidence: repository/ref/commit, workflow run, file inventory, bundle hash, OCI digest and signature reference.
- Deltas: xdelta3 VCDIFF from the prior verified channel bundle, reconstructed and byte-compared before publication. Full bundles remain available.
- Rollback: manual pointer change to a retained, verified version; no source downgrade.

## 2. Per-repository deployment power

| Repository | Artifact | Channels | Runtime boundary |
|---|---|---|---|
| DAK | x86_64 OS image, checksums and boot evidence | nightly / beta / stable | A/B update policy and feed; native slot writer, boot confirmation and production rollback are incomplete |
| Reaper | Windows Studio/toolchain bundle | nightly / beta / stable | Desktop package and feed; in-app updater and non-Windows installers remain unintegrated |
| Pytyliki | native C11 workstation archive | nightly / beta / stable | Windows binary and CI evidence; updater and Linux package build remain pending |
| OPlague | read-only device inspection bundle | nightly / beta / stable | Windows archive and feed; no driver deployment or device mutation |
| VentuSample | Qt desktop bundle and release manifest | nightly / beta / stable | Native audio distribution; updater, Linux packages and sample-pack CDN client remain pending |
| Kaskad | versioned mathematical research corpus | research | Immutable source/schema/vector snapshot; no auto-update client is appropriate |

Future formats in the canonical manifest (DEB, RPM, AppImage, MSIX, Android, DPAK) are targets, not claims that those installers already exist. Existing DAK package-manager and A/B updater modules remain policy contracts until trusted native providers are implemented.

## 3. Channels and recovery

`nightly` follows successful main-branch builds. `beta` follows prerelease tags. `stable` requires a reviewed semantic tag, production Environment, Vault Transit signing and all three verified mirrors. `research` is reserved for Kaskad corpus snapshots.

Immutable objects are stored by project/version. Feed pointers advance only after payload verification on all configured replicas. `previous.json` retains the prior pointer. The delta descriptor includes base/target versions and a SHA-256 digest; consumers must verify it before applying. Every client must fall back to the full bundle if the base version does not match or a delta cannot be validated.

`.github/workflows/delivery-channel-control.yml` is the operator-only promote/rollback entry point. It confirms that the target full bundle exists and matches its digest on all three replicas before changing the pointer.

## 4. Vault and signatures

GitHub Actions exchanges a short-lived OIDC JWT for a five-minute Vault token. Claims bind repository, ref and the DAK reusable workflow. Each project policy can read only its own S3 credential record and access its own non-exportable Transit signing key. Stable signatures use Vault Transit; nightly, beta and research artifacts use keyless Sigstore signing. No static Vault token, S3 password, private key or certificate is stored in GitHub or shipped to clients.

Provider-side S3 credentials must be limited to the relevant project's artifact/feed prefixes. Vault templates require administrator review and a real test login before release activation.

## 5. Delivery operations

The optional local stack combines OpenTelemetry Collector, Prometheus, Loki and Grafana. The Kubernetes Collector template uses two replicas, resource limits, hardened pod settings, PDB and CPU HPA; it expects an independently operated Loki endpoint. Compose is loopback-only and single-node, suitable for local validation rather than high availability.

Metrics/logs use OTLP. Traces are accepted but currently sent only to the Collector debug exporter; a persistent trace backend remains a deployment decision. Crash reports require explicit user submission. The Collector strips common identifying attributes as defense in depth. Feature flags are versioned signed JSON snapshots; defaults disable remote telemetry, crash uploads, automatic installation and experimental DAK A/B writing. Client SDKs and a management UI remain future work.

## 6. Required external setup

Before stable publication, provision three distinct HTTPS S3-compatible buckets; Vault JWT, KV v2 and Transit; six repository-scoped delivery roles plus a DAK operator role; six non-exportable Transit keys; scoped project credentials; GitHub repository variables; and a `release-production` Environment with required reviewers. Perform independent replica read/restore drills and define retention.

No bucket, cloud account, cluster, DNS record, Vault role, secret, key or certificate is provisioned by this repository commit. Stable publishing fails closed until the external prerequisites are configured.
