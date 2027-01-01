# Duck Application Release Matrix v1

**Canonical inventory:** [`catalogs/duck-applications.v1.json`](../catalogs/duck-applications.v1.json)  
**Schema:** [`schemas/duck-application-catalog.v1.schema.json`](../schemas/duck-application-catalog.v1.schema.json)  
**Validation:** `tools/validate_duck_application_catalog.py`  
**Reaper contracts:** `applications/runtime.rpr`, `applications/domain_contracts.rpr`, `applications/workflows.rpr`

## Release status

Duck has **51 canonical application identities**. Legacy lists are projections or aliases, not separate products: 36 Mora launcher/native entries (including the shell root), 32 DAK base-suite entries, 22 intended preinstalled products and 15 historical system-utility aliases.

| Current evidence state | Count | Meaning |
|---|---:|---|
| `partial-browser-prototype` | 30 | A Mora panel or browser prototype exists; it is not a native Duck application package. |
| `partial-user-space` | 6 | A bounded user-space implementation/source foundation exists; integration gates remain. |
| `specified` | 15 | Manifest, capability and data contracts are registered; native product implementation is not qualified. |
| **Verified native application packages** | **0** | No app is called production-ready solely because it has a catalogue entry or UI panel. |

## Per-application release gates

| Canonical ID | Application | Current evidence state | Distribution view | Main remaining release gate |
|---|---|---|---|---|
| `dak.settings` | Settings | specified | base-suite | Replace browser-local prototype state with a durable user-scoped native provider. |
| `dak.files` | Files | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `dak.calendar` | Calendar | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `dak.clock` | Clock | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `dak.notes` | Notes | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `dak.tasks` | Tasks and Reminders | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `dak.calculator` | Calculator | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `dak.browser` | Web Browser | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `dak.mail` | Mail | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `dak.contacts` | Contacts | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `dak.gallery` | Gallery | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `dak.media` | Audio and Video Player | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `dak.editor` | Text Editor and Document Viewer | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `dak.system-tools` | Terminal and System Monitor | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `dak.software-center` | Software Center and Updates | specified | base-suite | Implement the native frontend and domain services for the declared product scope. |
| `cockos` | Cockos | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `kavun` | Kavun | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `kabon` | Ka-bon | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `gloverty` | Gloverty | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `po` | Po | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `illidia` | Illidia | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `unify` | Unify | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `sestem` | Sestem | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `setupup` | SetupUP | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `orriganize` | Orriganize | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `abriganza` | Abriganza | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `olaab` | Olaab | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `concrete-thump` | Concrete Thump | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `seu-beu` | Seu-Beu | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `love-il` | Love-IL | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `poi` | Poi | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `poi-2` | Poi-2 | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `po-2` | Po-2 | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `gamecharager` | GameCharager | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `exedotexe` | EXEdotEXE | partial-browser-prototype | preinstalled | Replace browser-local prototype state with a durable user-scoped native provider. |
| `red-sparrow` | Red Sparrow / 赤雀 | partial-browser-prototype | mora-extension | Replace browser-local prototype state with a durable user-scoped native provider. |
| `mora-ai` | Mora AI | partial-browser-prototype | mora-extension | Replace browser-local prototype state with a durable user-scoped native provider. |
| `security` | Sentinel | partial-browser-prototype | mora-extension | Replace browser-local prototype state with a durable user-scoped native provider. |
| `updates` | Restore | partial-browser-prototype | mora-extension | Replace browser-local prototype state with a durable user-scoped native provider. |
| `runtime` | Bridge | partial-browser-prototype | mora-extension | Replace browser-local prototype state with a durable user-scoped native provider. |
| `workspace` | Control | partial-browser-prototype | mora-extension | Replace browser-local prototype state with a durable user-scoped native provider. |
| `provenance` | Proof | partial-browser-prototype | mora-extension | Replace browser-local prototype state with a durable user-scoped native provider. |
| `mora-boost` | Mora Boost | partial-browser-prototype | mora-extension | Replace browser-local prototype state with a durable user-scoped native provider. |
| `desktop` | Duck Desktop | partial-browser-prototype | mora-extension | Replace browser-local prototype state with a durable user-scoped native provider. |
| `mora-commons` | Mora Commons | partial-browser-prototype | mora-extension | Replace browser-local prototype state with a durable user-scoped native provider. |
| `dak.news` | Newspaper and News Feed | partial-user-space | base-suite | Integrate the native Mora/desktop reader with the authenticated news provider and offline cache. |
| `seamvault` | Seamvault | partial-user-space | base-suite | Connect the Reaper ledger to the native VFS and durable transaction provider. |
| `beelzebub-av` | Beelzebub AV | partial-user-space | preinstalled | Integrate the DAK capability-authorized scan/quarantine broker. |
| `jora` | Jora | partial-user-space | preinstalled | Complete native package-store and install-broker integration. |
| `potreby` | Potreby | partial-user-space | mora-extension | Integrate the native renderer, input/audio/display paths and full asset pipeline. |

| `mora-office` | Mora Office | partial-user-space | mora-extension | Qualify OOXML/ODF/PDF engines, formulas, rendering, secure storage, accessibility and signed cross-platform packages. |

## Production acceptance gates

An application can move to a production release only when all applicable gates have concrete source and test evidence:

1. **Native frontend:** packaged entrypoint launches in the intended Duck/Mora surface; keyboard, focus, scaling, reduced-motion and accessibility tests pass.
2. **Domain provider:** every declared capability resolves to an implemented versioned Duck service. A Reaper policy decision or browser-local function is not a provider.
3. **Authority and isolation:** the capability broker revalidates principal, app identity, target scope, object generation, consent, ABI and sandbox profile. No manifest may self-grant authority.
4. **Data safety:** durable user-scoped storage, bounded transactions, cancellation, autosave/recovery, backup and migration tests pass where data is mutable.
5. **Resource and network limits:** declared CPU/memory/queue/request budgets are enforced by the host provider; network defaults to deny and explicit opt-in is tested.
6. **End-to-end tests:** clean install, first launch, normal workflow, denial paths, upgrade, rollback, crash recovery and uninstall tests pass on each supported target.
7. **Distribution evidence:** reproducible package, digest/signature verification, SBOM/provenance, release manifest and install/remove/update evidence are present. Inclusion in a boot image is a separate image-build and emulator/hardware gate.

## Identity and workflow policy

The canonical ID is the durable package identity. Historical names such as `sys-settings`, `pkg-center`, `file-manager`, `os-calc` and `term-sysmon` resolve to the corresponding `dak.*` core application; they do not create additional app packages. Cross-app workflows are versioned metadata handoffs, each bounded to 65,536 bytes and requiring explicit user consent. Workflow admission never transfers files, performs network sync or executes privileged operations by itself.

The 563 Reaper system-program entry points are an OS utility/API surface, not 563 application packages. They remain separate from this 51-app product registry.
