# Межрепозиторные контракты Ivan-VHS

Формат обмена: vhs-exchange-envelope/1.0 с версией схемы, стабильным artifactId и contractId, UTC/timezone-aware createdAt, traceId, producer, типизированным payload, SHA-256 и provenance. Артефакт передаёт данные и происхождение; он не даёт права исполнять код, менять устройство, менять ОС или сливать PR.

| Репозиторий | Предоставляет | Потребляет | Граница |
|---|---|---|---|
| Pytyliki | processor profile, measurement receipt, processor control | processor control | read-only, bounded |
| Reaper | compiler diagnostics, app manifest, processor control | app manifest, processor control | explicit effects |
| OPlague | device inventory, package inspection | processor profile | read-only, no driver mutation |
| VentuSample | audio render, sample pack | app manifest | DSP/audio only here |
| DAK | application manifest, Duck capability | reviewed manifests and diagnostics | host preview != kernel |
| Kaskad | proof evidence | none | mathematics-only, finite computation != proof |
| Ynifed | decision record, federation manifest | app manifest, merge decision, proof evidence | snapshot imports only |
| MEMENTO | RIFT record | decision record | local-first lifecycle |
| SAM | merge decision, repo evidence | app manifest, compiler diagnostics, measurements | host rules authoritative |
| Kungen | curriculum unit | none | authored learning reference |

IDs immutable; incompatible semantics require a new major version. Consumers validate schema and source hashes. Integrations are opt-in and least-privilege. Project source-of-truth contracts remain authoritative. No shared runtime dependency is introduced.
