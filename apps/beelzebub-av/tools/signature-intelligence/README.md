# BAV Signature Intelligence

A local-first pipeline for importing real threat indicators and compiling large, compressed BAV hash catalogues. It does not fabricate hashes and does not download or execute malware samples.

## Why we do not generate fake terabytes

A random SHA-256 value is not a malware signature. Repeated hashes, synthetic labels and random byte patterns add storage cost without improving detection. BAV therefore imports provider evidence, validates records, deduplicates by digest and preserves provenance.

## Import MalwareBazaar hash metadata

MalwareBazaar requires an API key. Request one from the provider's authentication portal and keep it outside the repository and shell history.

Set the environment variable MALWAREBAZAAR_AUTH_KEY, then run from the DAK repository root:

    python3 apps/beelzebub-av/tools/signature-intelligence/ingest_malwarebazaar.py --selector 100 --out var/bav/intel/malwarebazaar.sha256

The selector may be 100 (latest 100 additions) or time (additions in the last 60 minutes). The importer calls only the metadata endpoint get_recent. It writes BAV's existing SHA256|HIGH|label format plus a JSONL provenance sidecar. It never calls sample-download endpoints.

HIGH is a BAV operator-priority label, not a provider confidence score. The imported feed remains unsigned and must not be represented as authenticated vendor intelligence. MalwareBazaar community API use is subject to its fair-use terms; commercial or for-profit deployments may require enhanced commercial access.

## Build compressed, deduplicated shards

Run:

    python3 apps/beelzebub-av/tools/signature-intelligence/pack_signatures.py --input var/bav/intel --output var/bav/signature-pack --shards 4096

The packer:
- validates SHA-256 and severity fields;
- imports one digest per line or BAV's SHA256|SEVERITY|LABEL records;
- deduplicates in a disk-backed SQLite staging index;
- emits deterministic gzip shards, sorted by digest prefix;
- writes a manifest with source-file checksums, shard checksums and record counts;
- refuses symlink inputs and refuses to overwrite an existing pack.

Choose 16, 256 or 4096 prefix buckets. 4096 buckets are useful when a large catalogue needs smaller independently transferable chunks. The exact storage footprint depends on real input feeds; the packer does not invent entries or claim to have generated terabytes.

## Trust and distribution

The manifest explicitly declares UNSIGNED_REQUIRES_BAV_ED25519_SIGNING. Hash checksums detect corruption but do not authenticate a publisher. Promotion to a trusted BAV release must use the existing BAV Ed25519 signing and verification process with a private key held outside the repository. API and signing keys must never be committed.

GitHub is for source code, schemas and small manifests—not a multi-terabyte indicator archive. Store large versioned packs in an operator-provisioned object-storage bucket or a dedicated mirror, then publish the signed manifest and shard checksums through the DAK release process. No object-storage credentials or bucket are currently configured by this change.

## Keep intelligence types separate

- MalwareBazaar: provider-reported file hashes and metadata, not the malware binaries.
- ClamAV: prefer the official updater and preserve the upstream signed CVD/CLD database. Do not modify an upstream database and claim its original signature authenticates the modified content.
- YARA rules: keep each upstream ruleset in a separately licensed component. The YARA-Rules/rules repository is GPL-2.0; review license compatibility before redistribution in BAV.
- URLs and domains: a separate network-IOC namespace, never mixed into the file SHA-256 feed.

## References

- MalwareBazaar API and authentication: https://bazaar.abuse.ch/api/
- MalwareBazaar fair use and enhanced commercial access: https://www.spamhaus.com/data-access/abusech-api/
- ClamAV signature formats and signed CVD databases: https://docs.clamav.net/manual/Signatures.html
- YARA-Rules collection and GPL-2.0 license: https://github.com/Yara-Rules/rules

## Tests

Run:

    python3 -m unittest discover -s apps/beelzebub-av/tools/signature-intelligence/tests -v

Tests cover strict record validation, severity validation, deduplication, sorted shard output and the unsigned trust state. The provider importer is network-dependent and requires an operator-supplied API key.

## Current BAV scanner integration limit

The current Swing scanner's in-memory SignatureCatalog is intentionally capped at 250,000 indicators and a 32 MiB feed file. It accepts HIGH and CRITICAL entries only. The compressed shard pack created here is an archival/distribution format; the current scanner does not load the multi-shard pack directly. A separate file-backed or memory-mapped lookup adapter and signed-pack activation path are required before terabyte-scale packs can be used during endpoint scans. Do not bypass these guards by splitting imports into repeated manual loads.
