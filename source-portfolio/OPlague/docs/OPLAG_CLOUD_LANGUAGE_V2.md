# OPLAG Cloud Language v2

**Language:** OPLAG  
**Source extension:** `.oplag`  
**Language header:** `oplag 2`  
**Manifest:** `oplag.manifest.v2`  
**Compiler:** `python -m oplag`  
**Maturity:** implemented static planning surface; provider execution is not implemented.

## Purpose

OPLAG Cloud v2 extends the existing declarative platform-manifest language with a typed, provider-neutral model for planning cloud workloads. It describes provider and region scopes, compute capacity, storage, queues, private networks, workload identity, services, autoscaling, replication, service objectives and resource dependencies.

The compiler validates and lowers these declarations into a deterministic JSON manifest. The manifest is a reviewable plan, not a deployment command or proof that a provider can supply the requested resources.

OPLAG v2 is an evolution of the existing OPLAG `.oplag` language. It is not the OPL `.opl` inspection-workflow language and does not replace OPlague's device, driver-package or evidence inspectors.

## Execution and security boundary

Cloud declarations are static metadata. They do not cause the compiler to contact a cloud provider or execute a workload.

- Provider API calls, provisioning, deletion, remote execution and secret resolution are unavailable.
- Network access remains disabled; `policy allow_network false` is fixed.
- Public network exposure is not accepted. The v2 network declaration supports private exposure only.
- Workload identity is a declaration, not a credential. Tokens, private keys and service-role keys are not source values or manifest outputs.
- Cloud planning does not read driver payloads, install or load drivers, mutate devices, change firmware or modify host configuration.
- Local OPLAG v1 compilation and OPlague's offline inspection workflows remain available without a network connection.

The fixed v2 policies are `allow_cloud_provisioning false`, `allow_remote_execution false`, `allow_public_network false` and `allow_secret_export false`. Attempting to set any of them to `true` is rejected.

## Program shape and grammar

OPLAG remains line-oriented: one declaration per line, ASCII keywords and identifiers, JSON-escaped quoted strings, and `#` comments. The existing 1 MiB source limit and bounded identifier/string rules remain in force.

```text
oplag 2
project wuxia.cloud_platform version "2.0.0" target "cloud-neutral"

cloud primary provider generic region "eu-central-1" topology multi_region
compute api_pool cloud primary class container min 2 max 12 cpu_millis 2000 memory_mib 4096
compute worker_pool cloud primary class serverless min 0 max 24 cpu_millis 1000 memory_mib 2048
storage evidence_archive cloud primary kind object retention_days 365 encryption required residency "eu-central-1"
queue evidence_events cloud primary max_messages 250000 visibility_seconds 60
network private_ingress cloud primary exposure private
identity service_identity cloud primary auth workload_identity

service inspection_api cloud primary kind api replicas 2 compute api_pool network private_ingress identity service_identity
service evidence_worker cloud primary kind worker replicas 1 compute worker_pool network private_ingress identity service_identity
autoscale worker_scaling target evidence_worker min 0 max 24 metric queue_depth
replica archive_replica source evidence_archive region "eu-west-1" mode async
slo api_slo target inspection_api availability_milli 99900 latency_ms 300
depends evidence_worker on evidence_events
depends evidence_worker on evidence_archive

policy allow_driver_install false
policy allow_dll_load false
policy allow_network false
policy allow_cloud_provisioning false
policy allow_remote_execution false
policy allow_public_network false
policy allow_secret_export false
policy static_inspection_only true
policy max_file_bytes 536870912
```

### Cloud declarations

| Declaration | Form | Meaning and validation |
|---|---|---|
| Provider scope | `cloud ID provider PROVIDER region "REGION" topology TOPOLOGY` | Provider is `generic`, `aws`, `azure` or `gcp`; topology is `single_region`, `multi_region` or `edge_federated`. |
| Compute pool | `compute ID cloud CLOUD class CLASS min N max N cpu_millis N memory_mib N` | Class is `serverless`, `container` or `virtual_machine`; minimum cannot exceed maximum; bounded CPU, memory and instance limits apply. |
| Storage | `storage ID cloud CLOUD kind KIND retention_days N encryption required residency "REGION"` | Kind is `object` or `block`; retention is 1–3650 days; encryption is mandatory; single-region residency must match the provider region. |
| Queue | `queue ID cloud CLOUD max_messages N visibility_seconds N` | Bounded queue depth and visibility timeout; it is a resource declaration, not a live queue. |
| Network | `network ID cloud CLOUD exposure private` | Private-only network exposure is supported in v2. Public exposure is rejected. |
| Identity | `identity ID cloud CLOUD auth workload_identity` | Declares workload identity intent without carrying credentials or granting access. |
| Service | `service ID cloud CLOUD kind KIND replicas N compute COMPUTE network NETWORK identity IDENTITY` | Kind is `api`, `worker` or `scheduler`; each reference must resolve to a compatible resource in the same provider scope. |
| Autoscaling | `autoscale ID target SERVICE min N max N metric METRIC` | Metric is `cpu`, `queue_depth` or `request_rate`; bounds must fit the target compute pool. |
| Replication | `replica ID source STORAGE region "REGION" mode MODE` | Mode is `async` or `sync`; target region must differ from source residency and require a multi-region or edge topology. |
| Service objective | `slo ID target SERVICE availability_milli N latency_ms N` | Availability is represented as thousandths of a percent (for example, `99900` means `99.900%`); latency is a bounded millisecond budget. |
| Dependency | `depends SOURCE on TARGET` | Adds a typed edge. Both endpoints must exist in the same provider scope; duplicate edges and cycles are rejected. |

IDs are unique across legacy platform resources and cloud declarations. Cloud resource references are resolved after parsing, so declarations may be written in any order. The compiler sorts output records for deterministic serialization.

### Resource bounds

| Dimension | v2 bound |
|---|---:|
| Source file | 1 MiB (inherited from OPLAG) |
| Cloud resources | 1,024 |
| Dependency edges | 4,096 |
| Compute instances | 0–128 minimum; 1–128 maximum |
| CPU | 1–64,000 millicores |
| Memory | 16–1,048,576 MiB |
| Queue message capacity | 1–1,000,000 |
| Queue visibility timeout | 1–43,200 seconds |
| Storage retention | 1–3,650 days |
| Service replicas | 1–128 |
| SLO latency | 1–600,000 ms |

These are compiler validation limits, not provider quotas or performance guarantees.

## The 20 named language capabilities

The requested genre terms are retained as English capability names. Each has a concrete role in the OPLAG cloud language model; they are not ornamental aliases or promises of an executable cloud runtime.

| # | Capability name | Language role | Cloud-language capability |
|---:|---|---|---|
| 1 | Martial Arts Fantasy | Language extension | Provider-neutral cloud model: providers, regions, topologies and workload plans. |
| 2 | Chinese Heroic Fantasy | Capability modifier | Resilient workload profiles, bounded replicas, autoscaling and multi-region planning. |
| 3 | Chinese Martial Arts Fiction | Functional extension | Typed compute, storage, queue, network, identity and service primitives. |
| 4 | Wuxia Fantasy | Effect mechanism | Explicit cloud effects and resource boundaries rather than implicit host access. |
| 5 | Jianghu Fiction | Syntax extension | Provider, region and topology declaration syntax. |
| 6 | Eastern Martial Arts | Semantic extension | Static type, reference, region and capacity validation. |
| 7 | Oriental Fantasy | Language-model extension | A declarative cloud resource graph with provenance-ready manifest records. |
| 8 | Swordplay Fantasy | System modifier | Dependency graph validation and cycle rejection. |
| 9 | Kung Fu Fantasy | Expressive extension | Queue-aware autoscaling and service-level objectives. |
| 10 | Chinese Swordplay | Language operator | The explicit `depends SOURCE on TARGET` relationship operator. |
| 11 | Ancient Chinese Fantasy | Language construct | Named provider and region scopes. |
| 12 | Wuxia | Functional extension | Deterministic lowering from source declarations to data-only manifests. |
| 13 | Xianxia | Type-system extension | Distinct cloud provider, compute, storage, queue, network, identity, service and SLO types. |
| 14 | Wuxia Fiction | Grammar extension | The versioned OPLAG Cloud v2 grammar. |
| 15 | Martial Hero Fiction | Transformation mechanism | Source-to-manifest lowering with stable identifiers and normalized ordering. |
| 16 | Chinese Action Fantasy | Cloud adapter | Provider-neutral adapter contracts; provider SDK execution remains outside this compiler. |
| 17 | Epic Swordsmanship | Compiler modifier | Compile-time cloud semantic and policy checks. |
| 18 | Eastern Swordplay | Compilation extension | Resource reference resolution and deterministic dependency ordering. |
| 19 | Historical Martial Arts Fantasy | Language-core extension | Bounded, offline-first cloud planning. |
| 20 | Mythic Martial Arts Fiction | Capability superstructure | A composable, versioned registry of the cloud language layers. |

The compiler emits this registry in the v2 manifest under `cloud.language_features`, so tools can inspect capability identifiers without parsing prose.

## Compilation and manifest

Run the compiler from the repository root:

```sh
python -m oplag check examples/cloud-platform.oplag
python -m oplag check examples/cloud-platform.oplag --json
python -m oplag build examples/cloud-platform.oplag --output build/cloud-platform.manifest.json
```

OPLAG v2 emits `oplag.manifest.v2`. Its cloud section contains:

- `providers`: normalized provider scopes with provider, region and topology;
- `resources`: typed compute, storage, queue, network, identity, service, autoscale, replica and SLO records;
- `dependencies`: sorted dependency edges;
- `language_features`: the twenty named capability records.

The execution envelope explicitly records `cloud_api_calls: false`, `cloud_resources_provisioned: false`, `remote_workload_executed: false` and `secrets_resolved: false`. The manifest schema requires those values to remain false.

## Versioning and compatibility

- `oplag 1` continues to compile to `oplag.manifest.v1` with its existing output contract.
- `oplag 2` compiles to `oplag.manifest.v2`; cloud declarations are rejected under the v1 header.
- The v2 schema is separate so strict v1 consumers do not receive unexpected fields.
- OPL `.opl` source files, parser, typed IR and bounded inspection runtime are unchanged.
- Provider adapters, cloud API calls, deployment, secret management and runtime orchestration require separately reviewed contracts and implementations; this language feature does not imply those capabilities.

## Current implementation status

**Implemented by this change:** OPLAG v2 source header, cloud declaration parser, bounded static validation, provider/resource reference checks, deterministic cloud manifest output, English capability registry, example and tests.

**Not implemented:** provider SDKs, cloud authentication, API access, live quota discovery, billing estimation, deployment, teardown, distributed workload execution, runtime telemetry or automatic synchronization.

OPLAG Cloud v2 is therefore a real language-level cloud planning and compilation capability, not a cloud provisioning product.
