# Klipot unified architecture v2

## Purpose

Klipot is the local-first defensive security control plane for Duck. It coordinates evidence from specialist providers and separates detection, policy recommendation and privileged host action.

## Layer model

```text
           Duck host / local operator
                     |
                     v
             Klipot local control
        Python CLI / Mora panel / report intake
                     |
          +----------+-----------+
          |          |           |
          v          v           v
      File scan   Event model   Host adapters
      adapters    + correlator  AV / firewall / sockets
          |          |           |
          +----------+-----------+
                     |
                     v
             Local evidence log
                     |
          +----------+-----------+
          |                      |
          v                      v
    C11 bounded evaluator    Reaper policy
    flow / IOC / signature   score / response class
          |                      |
          +-----------+----------+
                      |
                      v
             explicit action request
                      |
                      v
          host provider / native broker
        capability checks + audit + result
```

## Ownership

- **Python** owns the host-side CLI, supported provider adapters, report validation, local event correlation, policy orchestration, local audit journal and loopback control panel.
- **C11** owns bounded portable evaluation primitives. It does not open raw sockets, install a packet hook or take ambient host privileges.
- **Reaper** owns the policy source and contract assertions. It returns a classification or recommendation, never a privileged side effect.
- **Java Beelzebub AV** remains a specialist user-space scanner with its own explicit quarantine/restore workflow.
- **Go bridge** remains a loopback telemetry adapter for the Beelzebub event source.
- **Duck native security services** remain the owner of kernel capabilities, privileged operations and sensor provenance.

## Decision lifecycle

1. Receive a bounded report/event from an explicitly identified source.
2. Validate its schema and resource limits.
3. Normalize evidence without executing producer-supplied content.
4. Correlate records and retain causal/source references.
5. Evaluate local policy in monitor mode by default.
6. Produce a reasoned alert or action recommendation.
7. Require a separate, capability-checked host provider for any state change.
8. Record the actual provider result, not merely the requested action.

## Trust boundaries

An untrusted file, archive, report, rule bundle or event must not execute during ingestion. Unknown providers are not healthy providers. A score is not a probability unless calibrated. A local hash chain is not a signature. A Reaper contract is not kernel enforcement. A loopback UI is not a remote management plane.
