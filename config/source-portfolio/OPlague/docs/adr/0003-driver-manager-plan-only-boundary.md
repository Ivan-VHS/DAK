# ADR-0003: Driver management remains plan-only until a native service exists

- **Status:** Accepted
- **Date:** 2026-12-10
- **Context:** Driver installation, removal and rollback require operating-system authority and can interrupt boot, storage, graphics or network access. The existing OPlague application is intentionally read-only and its Windows service/device provider is not implemented.
- **Decision:** Introduce a platform-independent policy/planning crate. Candidate ranking, preflight, transaction transitions, offline metadata and shell notification policy may be implemented without system authority. A successful preflight must still produce a plan-only result. No elevated process, package runner, shell command or remote control endpoint is added.
- **Security requirements before mutation:** A future native service must authenticate the local client, independently revalidate device/package evidence, enforce exact user confirmation, verify the signed artifact, create a tested recovery point, serialize operations, and perform post-boot verification. Network devices additionally require an alternate recovery route.
- **Consequences:** The user interface can expose evidence and a complete proposed workflow without pretending that driver changes are active. Real install/remove/rollback controls remain unavailable until a separately reviewed native backend and platform integration tests exist.
- **Related:** docs/DRIVER_SHELL_MANAGER_V1.md, crates/oplague-manager/, integrations/reaper/udrv_inspection_policy.rpr.
