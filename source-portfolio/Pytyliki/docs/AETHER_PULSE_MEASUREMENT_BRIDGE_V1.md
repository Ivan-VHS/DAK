# AETHER-PULSE measurement bridge — Pytyliki integration v1

**Status:** proposed adapter boundary; no telemetry bridge or background collector is implemented  
**Provider owner:** Pytyliki  
**Consumer and product owner:** DAK AETHER-PULSE  
**Canonical profile:** [DAK AETHER-PULSE architecture v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/AETHER_PULSE_ARCHITECTURE_V1.md)

## Responsibility

Pytyliki may provide optional, locally computed diagnostic values when a user explicitly starts a measurement in Pytyliki or invokes a future caller-owned measurement API. It is not an AETHER-PULSE service, background agent, sensor broker or cross-device transport.

Pytyliki's current CPU discovery, bounded CPU/memory workloads and TRACE measurement history remain the authority for the data they actually measure. A caller must not interpret a benchmark result as a live background sample or infer unavailable OS metrics.

## Allowed bridge shape

A future bridge may return a bounded record of aggregate values and explicit availability states:

- CPU pressure derived from a documented OS or current Pytyliki measurement;
- memory pressure only where the OS publishes a comparable aggregate value;
- thermal pressure only where a documented OS API provides a trustworthy platform-level state;
- I/O pressure only where a documented source exposes a bounded aggregate queue/throttling indicator.

The DAK canonical schema remains the only AETHER-PULSE interchange contract. Pytyliki must not fork the field names, invent missing values, attach device serials, process names, command lines or stable hardware fingerprints, or serialize raw traces by default.

## Hard constraints

1. No background polling, timer loop or auto-start is added to Pytyliki.
2. No network transport, RMSP client, remote process control or cross-device pairing is added to Pytyliki.
3. No access to microphone, acoustic spectrum, Wi-Fi CSI, magnetometer, camera, location, clipboard, keystrokes, screen contents or cognitive/presence signals.
4. No writes to firmware, voltage, CPU frequency or system power plan; no global scheduler change.
5. Any future thread-placement effect remains within the existing Pytyliki explicit-consent and current-thread boundary.
6. Caller-owned buffers, bounded sizes, checked arithmetic, explicit units and unavailable-value states are mandatory.
7. The user initiates a measurement; the result is returned to that caller. A contract or example does not count as a shipped bridge.

## Implementation gate

A bridge is not ready until a C11 API and ABI are designed, ownership and buffer lifetime are tested, schema parity is verified against DAK, unavailable/invalid metrics are preserved, and opt-in behavior is covered by native tests. Until those gates pass, the integration status remains **proposed / not implemented**.

