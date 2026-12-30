# DIGITAL NECROPOLIS — Post-Mortem Integration v2.0

**Protocol ID:** `digital-necropolis.post-mortem.v2`  
**Architect:** Ivan-VHS / Infernal Systems  
**Parent programs:** Life Continuity Observatory (LCO) · Crystalline Pact (CP)  
**Document class:** interdisciplinary research, digital-heritage and infrastructure specification  
**Status:** Alpha research architecture — not a brain-uploading technology or proof of consciousness continuation  
**Revision:** 2026-12-05

## Executive statement

**Digital Necropolis (DN)** is a proposed distributed archive and computational environment for preserving a person's authorized digital remains, memories, records, media, creative works and contextual information after death. It may also host clearly disclosed AI-generated memorial agents derived from those materials, under pre-declared permissions and governance.

The protocol separates four different things:

1. **Digital remains:** files, messages, recordings, photographs, public works, private records and other artifacts associated with a person.
2. **Personal-data archive:** an organized, provenance-preserving, access-controlled collection with documented rights and retention rules.
3. **Digital persona approximation:** an AI model that generates outputs based on an authorized selection of a person's records, with explicit disclosure that it is a generated approximation.
4. **Whole-brain emulation / consciousness continuity:** a hypothetical research goal requiring validated brain measurement, functional modelling and unresolved scientific and philosophical work.

These categories are not interchangeable. An archive is not a person; a model trained on a person's data is not demonstrated to be that person; a connectome is not by itself a complete account of memory, neural dynamics, embodiment or consciousness. The MIT McGovern Institute described whole-brain emulation in September 2026 as hypothetical and beyond current brain-mapping capabilities; it noted that mapping even a fly brain required a large, multi-year collaboration and that a mouse-brain map remained a major future task ([MIT McGovern Institute, 2 September 2026](https://mcgovern.mit.edu/2026/09/02/can-and-should-consciousness-be-uploaded-to-a-machine/)).

DN therefore promises **durable, governed access to authorized records**, not survival of subjective experience. "Necropolis" is a project name for a memory infrastructure, not a claim that the deceased live inside servers.

## 0. Epistemic and normative status

| Label | Meaning |
|---|---|
| `ESTABLISHED` | demonstrated capability within a defined scope |
| `IMPLEMENTED` | shipped software or hardware with verified tests |
| `RESEARCH` | active investigation with a stated method |
| `HYPOTHESIS` | falsifiable proposition awaiting evidence |
| `SPECULATIVE` | concept without demonstrated implementation |
| `FICTIONAL` | narrative term, metaphor or world-building element |

The protocol distinguishes design intent from implemented behavior. No interface may describe a speculative digital person, uploaded consciousness, identity transfer or post-mortem interaction as scientifically achieved.

## I. Post-mortem ontology — consciousness as a network

### I.1. The Digital Remains Record

A **Digital Remains Record (DRR)** is an authorized, provenance-preserving collection of digital artifacts and metadata. It may include text, photographs, audio, video, creative projects, correspondence, publications, preferences and user-approved biographical annotations.

A DRR records:
- pseudonymous archive ID and source-subject reference;
- the source of every artifact and how it was obtained;
- time period, capture method, format, authenticity/integrity status and known gaps;
- ownership, licensing and third-party data restrictions;
- consent directive, permitted purposes, retention period and steward/executor;
- cryptographic digests, version history, replicas and migration history;
- corrections, disputes, deletion requests and audit events.

A data collection is not a complete biography. It can be partial, biased, inaccurate, manipulated or contextually incomplete. Every model and interface must preserve those limitations.

### I.2. Four levels of digital continuity

| Level | DN object | What it can support | What it does not prove |
|---|---|---|---|
| DN-1 | Digital archive | Search, retrieval, preservation and contextual browsing | Consciousness or personality continuity |
| DN-2 | Curated memorial interface | Human-reviewed biography, timelines, voice/media playback | A living subject |
| DN-3 | Digital persona approximation | Disclosed generative interaction derived from authorized data | Same identity, subjective experience or intent of the deceased |
| DN-4 | Whole-brain emulation research | Experiments on validated neural/functional models if ever feasible | Achieved human upload or survival |

The `continuity_claim` for a persona approximation must default to `not_claimed`. If future research produces stronger evidence, its scope and limits require independent review; a product owner cannot promote that status through branding or model confidence alone.

### I.3. Identity and instance semantics

The original archive, each derived model, every running agent instance and every generated artifact receive separate identifiers. Derivative instances inherit provenance links but do not inherit the original person's legal identity or become the original subject.

A generated instance must disclose itself as an AI-generated memorial or research model. It must not present inferred statements as direct quotations or verified wishes. Outputs must carry model version, source-set version, uncertainty/coverage limits and a means to report errors.

## II. Digital Dashboard — governed access, not unrestricted root

The **Digital Dashboard** is an authenticated interface to an authorized archive or model. It may provide:
- search and retrieval across approved records;
- permitted interactions with a disclosed memorial agent;
- media playback, timelines, biographies and annotations;
- controlled learning and research workspaces;
- interaction between separate archive agents where both archive directives permit it;
- export, correction, suspension and deletion workflows.

A deceased person's avatar does **not** receive automatic root privileges over the Internet, operating systems, other people's accounts or physical infrastructure. Root is a platform-administration capability, not a personal entitlement.

Access follows least privilege and zero-trust principles:
- no global credentials or shared root tokens;
- per-instance identities, scoped capabilities and time-limited credentials;
- separate read, write, export, publish and external-action grants;
- network egress allowlists and resource quotas;
- isolated execution environments and immutable audit events;
- human approval for high-impact external actions;
- immediate suspension, revocation and incident-response paths.

Default access is archive-read-only. Any broader scope must be explicitly authorized in the relevant data directive and technically enforced.

## III. Consciousness Manufacturing — renamed Persona Instance Generation

The original phrase **Consciousness Manufacturing** is retained as a historical heading in the conceptual archive, but the engineering capability is named **Persona Instance Generation (PIG)**. Current AI systems can generate a model that imitates selected language, preferences or patterns from data; this is not evidence that a person's consciousness has been copied or recreated.

Each generated instance must declare:
- source archive and allowed source subsets;
- model family, version, training/fine-tuning method and evaluation date;
- provenance and known coverage gaps;
- prohibited inferences and disallowed uses;
- whether voice, image or biometric traits are synthetically generated;
- disclosure text and watermark/traceability method;
- action permissions and expiry/review interval;
- lineage to prior model versions and other derivative instances.

Multiple task-specific instances may be generated only as **separate derivative software agents**. They do not establish multiple copies of a person's subjective consciousness. Their outputs must not be attributed to the deceased as authentic new statements.

The original digital archive remains immutable at the source layer; models are disposable, versioned derivatives. A generated instance can be suspended or deleted without destroying the preserved source archive, unless the person's directive requires broader erasure.

## IV. Vertical Stack — distributed memory infrastructure

The **Vertical Stack** is a physical and logical design pattern for high-resilience archival compute. It is not a claim that underground or high-rise server buildings are inherently safer.

### IV.1. Layered architecture

1. **Archive layer:** versioned object storage, metadata catalogue, encrypted evidence ledger and preservation manifests.
2. **Compute layer:** isolated search, retrieval, indexing, transcription and model-inference workloads.
3. **Identity and policy layer:** consent directives, delegated stewardship, capability issuance, revocation and access logging.
4. **Network layer:** segmented management, storage, service and user networks; encrypted links; redundant physical paths.
5. **Facility layer:** racks, power distribution, thermal management, fire detection/suppression, physical access and maintenance routes.
6. **Continuity layer:** replicated copies, backup/restore, tested recovery procedures and migration to replacement media.

Physical placement is selected using seismic, flood, wildfire, extreme-heat, water, grid and logistics assessments. Underground installations can introduce groundwater, flood and egress risks; tall installations can introduce wind, structural and access constraints. Site selection must evaluate both.

### IV.2. Cooling and environmental control

"Natural circulation through porous ceilings" is a design hypothesis, not a universal cooling system. The facility model must include heat loads, inlet temperature, humidity, filtration, pressure drop, hot/cold aisle separation, fan energy, cooling-fluid paths, heat rejection, redundancy and maintenance.

Use an environment-specific combination of:
- hot-aisle/cold-aisle containment;
- filtered airside economization when ambient conditions permit;
- waterside economizers or dry coolers where suitable;
- direct-to-chip or other liquid-assisted cooling for high-density compute;
- heat recovery where a dependable heat consumer exists;
- rack-inlet and component-level monitoring.

Cooling design must not assume that natural ventilation alone can maintain every rack's allowable envelope. The U.S. Department of Energy's data-center design guide describes economizers and system-level efficiency measures; ITU-T L.1308 (December 2025) recommends selecting cooling to match climate, load density, water constraints and resilience ([DOE guide](https://www.energy.gov/sites/default/files/2024-07/best-practice-guide-data-center-design.pdf), [ITU-T L.1308](https://www.itu.int/rec/dologin_pub.asp?id=T-REC-L.1308-202512-I%21%21PDF-E&lang=e&type=items)).

### IV.3. Failure and resilience contract

- No single rack, storage device, switch, power feed, cooling loop or robotic unit is a single point of failure.
- Replica diversity must cover independent failure domains; replicas in one room are not independent disaster copies.
- Backups are tested by restoration, not merely by successful write.
- Data integrity is verified using cryptographic hashes and scheduled fixity checks.
- Access policy, metadata and cryptographic-key recovery are preserved alongside content.
- Facility safety, human egress and manual maintenance access take precedence over autonomous uptime.

## V. Citadel Drones — autonomous facility maintenance

**Citadel Drones** is the project's proposed robotic maintenance family. "Green Men" is a visual/design nickname, not a required humanoid morphology. The reference to fictional robotic swarms is inspiration only.

### V.1. Permitted task classes

- visual/thermal inspection of aisles and equipment exteriors;
- inventory and barcode/asset-tag verification;
- non-invasive dust and surface inspection;
- connector and cable inspection while equipment is safely isolated;
- delivery of approved replacement modules to a human technician;
- routine environmental telemetry collection;
- safe return-to-dock, battery management and fault reporting.

Initial versions are inspection/assistance robots, not autonomous technicians working inside energized high-voltage equipment or opening cryogenic containment.

### V.2. Swarm coordination

The swarm uses authenticated network messaging, signed firmware, per-device identity, bounded task leases, collision avoidance, localization confidence, emergency-stop channels and human-supervised escalation. Magnetic impulses are not accepted as the assumed primary communication protocol: their range, interference, coupling and information capacity would require independent engineering demonstration.

No robot may:
- change cryostat parameters or transfer cryogens;
- operate high-voltage equipment without a qualified safety system;
- bypass lockout/tagout or physical interlocks;
- alter archive permissions or delete records;
- act outside its assigned zone and task capability;
- self-replicate, rewrite its own privileges or deploy unreviewed firmware.

### V.3. Resilience and degradation

When communications, localization, obstacle sensing, power or integrity checks fail, the robot enters a bounded safe state and reports uncertainty. A swarm coordinator cannot override local emergency stop. Maintenance logs become signed evidence records in the facility ledger.

## VI. Communication fabric — cable and connector evolution

### VI.1. Active connector / Servitor concept

A "servitor" is a conceptual name for an intelligent, serviceable connector module. The engineering implementation may provide:
- link and lane diagnostics;
- cable/module identity and health telemetry;
- insertion/latch detection;
- temperature and electrical fault monitoring;
- guided isolation and replacement workflow;
- optional active optical conversion where the link standard supports it.

A connector must not autonomously clean or align energized contacts. Any contact maintenance requires equipment isolation and a physically safe procedure. "100% signal integrity" is not a valid guarantee; systems specify bit-error rate, link budget, fault detection and recovery behavior.

### VI.2. Cable profile

The **Cable New Generation** concept is implemented as a managed interconnect, not a novel physical force:
- optical fiber for high-bandwidth data over appropriate distances and in high-density network fabrics;
- copper conductors for power and suitable short electrical data links;
- active optical cable modules where transceiver integration is justified;
- separate power and data paths, shielding/grounding and serviceable strain relief;
- authenticated link endpoints, telemetry and fault localization.

The claim that information travels as "magnetic flows at the speed of thought" is a metaphor. Copper uses guided electromagnetic signals; fiber carries modulated light. Existing optical fiber remains a core modern data-center technology rather than an obsolete medium: ITU-T's October 2025 optical-network report explicitly describes optical interconnects for data-centre networking and AI workloads, and IEEE 802.3dk-2026 specifies current 100 Gb/s optical interfaces ([ITU-T GSTR-ION-2030](https://www.itu.int/epublications/publication/itu-t-gstr-ion-2030-2025-10-technical-report-on-international-optical-networks-towards-2030-and-beyond), [IEEE 802.3dk-2026](https://standards.ieee.org/ieee/802.3dk/11116/)).

### VI.3. Polymeric protection

PP may be evaluated as a cable jacket, duct liner or mechanical spacer only after flame, smoke, temperature, flex, abrasion, chemical and ageing tests. Exact polymer grade and additives must be specified. The jacket is not an electromagnetic shield unless a separately engineered conductive layer and grounding scheme provide that function.

## VII. Media stack — Paper → Magnetic Tape → Solid-State Module

The three-stage stack is a **logical preservation workflow**, not a literal physical transformation of a book.

### VII.1. Paper to digital archive

Original paper books and records are preserved as artifacts. Where rights and condition permit, they are digitized using imaging, scanning, OCR/HTR, human correction, layout capture and metadata extraction. The original is not destroyed or pulped as a condition of digitization.

Every digitized item stores:
- image/master file and preservation format;
- OCR/HTR output with confidence and page/region coordinates;
- language, edition, author/creator and rights;
- provenance and chain of custody;
- content hash and derivative relationships;
- validation/correction record.

### VII.2. Magnetic tape archive

The cassette motif is retained as an accessible physical metaphor. The engineering archive uses qualified data-tape formats, controlled storage, verified copies and scheduled migration.

Magnetic media are not perpetual. U.S. National Archives guidance notes degradation risks and recommends copying/reformatting significant tapes; it also advises multiple copies and climate-controlled storage ([NARA: Machine-Readable Media](https://www.archives.gov/preservation/holdings-maintenance/machine-readable)). NIST IR 8387 lists tape as a useful archival medium but emphasizes migration and future reader availability rather than indefinite unattended retention ([NIST IR 8387, 2022](https://doi.org/10.6028/NIST.IR.8387)).

### VII.3. Solid-State Implants — engineering reinterpretation

**Solid-State Implant** is retained as a project label for a small removable solid-state archive module, not a neural implant or an actual port inserted into a digital consciousness.

The module may contain encrypted indexes, cached records, model manifests, signed recovery metadata or a compact subset of archive objects. It must not be described as storing all human knowledge or retaining data for centuries without power. Retention depends on medium, temperature, write history, controller, error correction, storage conditions and refresh/migration schedule.

No single medium is trusted forever. The archive uses at least two media classes where practical, multiple geographic failure domains, open formats, cryptographic hashes, periodic media refresh and tested restoration. Tape, SSD, HDD and optical media have different failure modes and lifecycle costs.

## VIII. Paper circuits and material economy

Conductive paper and paper-based electronics are research/low-power prototyping materials, not universal replacements for printed circuit boards. Their feasibility depends on conductivity, moisture sensitivity, mechanical durability, current capacity, insulation, fire behavior and manufacturability.

Recycling follows material-specific waste handling. Incineration is not an automatic recovery route: emissions, residues, energy recovery efficiency and local environmental rules must be assessed. No facility process burns archival originals or personal records without explicit authorization and documented destruction policy.

## IX. Floors, ceilings and building envelope

### IX.1. Recycled-PU floor systems

A recycled polyurethane floor is a candidate building finish. Its specification must measure abrasion, slip resistance when dry/wet, fire and smoke classification, VOC emissions, cleaning-agent compatibility, static-control performance and ageing.

"Self-healing" requires a demonstrated repair mechanism and quantified scratch-recovery tests. Antimicrobial claims require validated efficacy and must not replace cleaning or infection-control procedures.

Step-energy harvesting may power low-power sensors or counters in a defined demonstration. A 2025 IEEE floor-mat study reported approximately 60 µW per footstep for its triboelectric harvester, illustrating why output must be measured against the load; it cannot be assumed to power server racks or materially offset facility energy without a complete energy budget ([IEEE Sensors Letters, 14 July 2025](https://doi.org/10.1109/LSENS.2025.3589020)).

### IX.2. Fortified ceilings and structural load paths

Primary building loads are designed by qualified structural engineers using applicable codes and materials with established load-bearing properties. Reinforced concrete and structural steel may form the main load path. PP fibers can be considered as supplementary concrete additives for specific crack-control or toughness objectives, but ordinary PP fiber is not a replacement for structural rebar; a 2026 concrete study explicitly treats them as secondary micro-reinforcement rather than primary tensile reinforcement ([Journal of Composites Science, 2026](https://doi.org/10.3390/jcs10080396)).

Ceilings and floor slabs require validated rack live-load allowances, seismic restraint, vibration limits, fire compartmentation, drainage and safe service access. Cable/ventilation paths should remain inspectable and replaceable. Electromagnetic shielding requires a tested conductive enclosure and bonding/grounding design; plain concrete and polypropylene do not automatically provide shielding.

## X. Digital estate governance and subject rights

Post-mortem digital assets create governance obligations that are distinct from technical storage. A 2025/2026 *AI & Society* paper on human digital remains and posthumous digital twins identifies risks involving privacy, autonomy, data stewardship, identity and erasure ([Cunneen et al., published 3 October 2025; volume 2026](https://doi.org/10.1007/s00146-025-02514-4)).

DN requires a **Digital Directive** prepared while the person can exercise their rights, and interpreted under applicable law:
- what may be preserved, shared, modelled, published or deleted;
- which people may access which records;
- whether generative persona interaction is allowed;
- which subjects and third-party records are excluded;
- what a steward/executor may decide;
- how disputes, corrections, revocation and expiry are handled;
- whether future model training is allowed;
- whether derivative copies may be made and for what tasks;
- how a model is suspended or erased.

A relative, employer, platform or archive operator cannot assume that possession of a device or file grants permission to create a digital replica. Third-party correspondence, private images, biometrics, medical records and confidential work require separate lawful handling. Access and data-processing obligations vary by jurisdiction; this specification does not replace legal review.

## XI. Digital Necropolis information board — MORA

The DAK/MORA interface adds eight panels:

1. **Archive Registry:** archive IDs, provenance, status and lawful stewardship reference.
2. **Digital Estate & Directives:** consent scope, executor, allowed purposes, restrictions and expiry.
3. **Asset Preservation:** file integrity, format, metadata, storage copies, fixity failures and migration needs.
4. **Persona Catalogue:** model version, source coverage, disclosure, derivative lineage and status.
5. **Agent Operations:** per-instance capabilities, network scope, quota, audit trail and suspension.
6. **Necropolis Infrastructure:** server racks, power, cooling, facility climate, redundancy and recovery readiness.
7. **Citadel Robotics:** drone inventory, zones, maintenance queue, safety state and human escalation.
8. **Media & Knowledge Stack:** digitization queue, OCR confidence, tape-media condition, solid-state modules and restoration tests.

Every interface must visibly distinguish an archive, a memorial representation, an AI persona approximation and a speculative whole-brain-emulation research record.

## XII. System architecture and cross-repository ownership

| Repository | DN responsibility |
|---|---|
| Kaskad | Ontology, research claims, continuity definitions, evidence limits and formal review |
| Reaper | Typed archive workflows, policy evaluation, agent capability declarations, provenance-aware dataflow |
| Pytyliki | Bounded checksums, media integrity, numeric telemetry, resource and reliability measurements |
| OPlague | Read-only inventory/evidence for storage, network, environmental and robotics hardware/package surfaces |
| VentuSample | Audio-memory preservation, offline media rendering, provenance-aware previews and accessibility |
| DAK | Archive registry, directives, backend service composition, storage ledger, agent runtime boundary and MORA dashboards |

The Reaper workflow must not issue broad root privileges. Pytyliki numeric/integrity kernels must remain separate from policy and identity decisions. OPlague remains read-only for hardware/package inspection. VentuSample preserves original media and emits derivatives with manifests. DAK coordinates the platform but must not claim consciousness transfer.

## XIII. Falsifiable research and engineering programme

| ID | Proposition | Evaluation / falsification |
|---|---|---|
| DN-H01 | A governed archive can preserve artifact authenticity and provenance across format migration | Hash/metadata mismatch, undocumented transformation or failed recovery falsifies acceptance |
| DN-H02 | A persona approximation can reproduce selected declared behavioral/textual features within a measured evaluation scope | Held-out evaluation fails or model outputs invent unsupported facts beyond tolerance |
| DN-H03 | Multi-copy, multi-media preservation plus scheduled fixity/migration reduces undetected archive loss | Restore exercises, hash checks and failure-domain tests do not show required reliability |
| DN-H04 | Facility cooling and energy controls maintain equipment envelopes at lower measured energy/water cost | Load and seasonal tests show thermal violations or no claimed efficiency improvement |
| DN-H05 | Robotic inspection reduces routine inspection effort without increasing safety incidents | Human-reviewed field trials show unacceptable collision, unsafe access or false-negative rates |
| DN-H06 | Active interconnect diagnostics reduce mean time to detect link faults | Controlled fault injection shows no improvement or creates new failure modes |
| DN-H07 | Post-mortem digital directives are understandable, enforceable and revocable | User testing or legal review identifies ambiguity, coercion or unenforceable choices |
| DN-H08 | Whole-brain emulation can reproduce defined functions of an individual brain | This remains a long-horizon research question; success requires validated neural measurements and behavioral/functional equivalence, not a text persona |

## XIV. Alpha-Genesis implementation roadmap

1. **DN-1 — Digital Estate:** define Digital Directive, archive manifest, provenance, identity references and retention lifecycle.
2. **DN-2 — Preservation Core:** implement object storage, content hashes, fixity checks, versioning, media migration and restoration tests.
3. **DN-3 — Dashboard:** implement MORA archive, permissions, media viewer, export and deletion/suspension workflows.
4. **DN-4 — Persona Sandbox:** only with explicit directive, implement a disclosed retrieval/generative agent with least privilege, source citations and no root access.
5. **DN-5 — Facility Observability:** add power, cooling, storage, network and environmental health records.
6. **DN-6 — Citadel Robotics:** begin with simulation and non-invasive inspection; physical pilots require a separate robotics safety case.
7. **DN-7 — Media Stack:** digitization, archival tape workflow, removable solid-state modules and scheduled migration.
8. **DN-Ω — Consciousness research:** remain speculative until the required science, ethics, legal status and independent evidence exist.

## Final engineering statement

Digital Necropolis is ready as a **digital-heritage, post-mortem data-governance and resilient archive architecture**. Its first deliverable is a secure digital estate and verifiable preservation system. Its optional memorial agents are derivative AI representations with explicit disclosure and consent controls.

Human consciousness upload, identity transfer, an Internet-native afterlife and guaranteed centuries-long storage are not established capabilities. The protocol does not claim that death has been defeated. It creates a governed technical path for protecting information, memory artifacts and authorized digital representations while keeping the scientific and ethical boundaries visible.

## Sources

- MIT McGovern Institute, [Can (and should) consciousness be uploaded to a machine?](https://mcgovern.mit.edu/2026/09/02/can-and-should-consciousness-be-uploaded-to-a-machine/), 2 September 2026.
- Cunneen et al., [From bones to bytes: governance challenges of human digital remains and posthumous digital human twins](https://doi.org/10.1007/s00146-025-02514-4), *AI & Society*, published 3 October 2025; volume 2026.
- U.S. National Archives, [Machine-Readable Media](https://www.archives.gov/preservation/holdings-maintenance/machine-readable).
- NIST, [IR 8387: Digital Evidence Preservation](https://doi.org/10.6028/NIST.IR.8387), 2022.
- U.S. Department of Energy, [Best Practices Guide for Energy-Efficient Data Center Design](https://www.energy.gov/sites/default/files/2024-07/best-practice-guide-data-center-design.pdf), 2024.
- ITU-T, [L.1308: Guidelines for low-carbon data centres](https://www.itu.int/rec/dologin_pub.asp?id=T-REC-L.1308-202512-I%21%21PDF-E&lang=e&type=items), December 2025.
- ITU-T, [GSTR-ION-2030: Technical report on international optical networks towards 2030 and beyond](https://www.itu.int/epublications/publication/itu-t-gstr-ion-2030-2025-10-technical-report-on-international-optical-networks-towards-2030-and-beyond), October 2025.
- IEEE, [802.3dk-2026: Bidirectional 100 Gb/s Optical Access PHYs](https://standards.ieee.org/ieee/802.3dk/11116/), published 24 April 2026.
- IEEE Sensors Letters, [Sustainable Occupancy Sensing Platform via Triboelectric and Piezoresistive Pressure Sensors](https://doi.org/10.1109/LSENS.2025.3589020), published 14 July 2025.
- [Effect of Polypropylene Fibre Dosage on Portland Cement Concrete](https://doi.org/10.3390/jcs10080396), *Journal of Composites Science*, 2026.
