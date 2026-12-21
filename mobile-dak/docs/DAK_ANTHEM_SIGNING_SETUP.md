# Protected Android signing setup

The release workflow is intentionally fail-closed. A tag cannot produce a signed release until the repository owner configures four Actions secrets in Settings → Secrets and variables → Actions:

- `DAK_ANTHEM_KEYSTORE_BASE64`: base64 of a release-only JKS/PKCS12 keystore
- `DAK_ANTHEM_STORE_PASSWORD`
- `DAK_ANTHEM_KEY_ALIAS`
- `DAK_ANTHEM_KEY_PASSWORD`

Generate and retain the keystore offline in a secure vault; never commit it, place it in an issue, or reuse a debug key. Keep an encrypted backup and documented recovery/rotation plan. Limit who can trigger protected release workflows and who can modify workflow files. Rotate credentials if runner logs or artifacts may have exposed them.

The workflow checks secrets before Gradle, signs APK/AAB, emits SHA-256 and dependency inventory, uploads outputs and attests build provenance. This pipeline has not yet been executed with owner-managed signing secrets. A debug APK is not a production release.
