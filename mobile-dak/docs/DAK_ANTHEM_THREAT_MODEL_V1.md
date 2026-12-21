# DAK ANTHEM Threat Model v1

## Assets
User files and notes; device identity; capability grants; package integrity; service outputs; signing credentials; session tokens and adapter provenance.

## Trust boundaries
Mobile UI and PWA are untrusted. Android host is the authorization boundary. Peer repositories provide domain logic but do not independently grant device privileges. External files and adapter responses are untrusted inputs. Build and signing infrastructure is a separate trust domain.

## Threats and controls
- Arbitrary command execution: no shell capability; capability IDs are allowlisted and typed.
- Privilege escalation: host verifies caller, grant, session epoch, app identity and permission before every operation.
- Malformed/oversized payload: schema validation, byte and field bounds, timeouts and quotas.
- Replay/stale session: request IDs, nonce/session epoch, expiration and revocation.
- Fake telemetry: every measurement includes provider, timestamp, units and evidence state; unsupported is not zero.
- File exfiltration: user-mediated SAF picker, scoped URI grants, no background enumeration.
- Driver/package tampering: read-only inspection by default, hashes/signature verification; never silently install.
- Supply-chain compromise: pinned toolchain/dependencies, lock/verification metadata, SBOM, provenance and signed release.
- Secret exposure: release signing key in protected CI secrets, never in repo or build artifact; rotate on suspected compromise.
- UI deception: all preview and unavailable states explicit; no simulated data presented as device fact.

## Operational requirements
Minimize permissions, fail closed, log security-relevant events without sensitive payloads, support host disconnect and grant revocation, define retention/deletion, and test these controls on emulator and physical device.
