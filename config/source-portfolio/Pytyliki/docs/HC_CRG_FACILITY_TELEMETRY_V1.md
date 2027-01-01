# HC-CRG Facility Telemetry Contract v1

**Owner:** Pytyliki  
**Status:** versioned data contract and example; no biological or clinical instrumentation is implemented  
**Schema:** [hc-crg-facility-telemetry.v1.schema.json](../schemas/hc-crg-facility-telemetry.v1.schema.json)  
**Contract:** [hc-crg-facility-telemetry.v1.json](../contracts/hc-crg-facility-telemetry.v1.json)

## Responsibility

Pytyliki owns bounded, explainable, read-only measurement of facility infrastructure. In HC-CRG this means recording telemetry already exposed by independently qualified facility sensors and gateways: temperature, pressure, fluid-level indication, flow indication, power status, door state and equipment vibration. This is not a sensor driver, cryogenic controller, perfusion controller or medical monitor.

The collector boundary remains read-only. It must not change setpoints, open valves, drive pumps, switch power, update firmware, load drivers or trigger cooling/rewarming. Missing values remain null with an explicit quality state; they are never rewritten as zero or treated as safe.

## Envelope

Each report binds:
- an opaque site and node reference, not a street address;
- an observation timestamp and collector build;
- a bounded list of sensor readings;
- units, sequence numbers, calibration status and quality status;
- local-only data governance and explicit export approval.

The example is synthetic and exists only to document shape. It is not a measured facility dataset and defines no clinical or cryogenic safety thresholds.

## Bounds and trust

The v1 exchange contract caps a batch at 256 sensor readings and 1 MiB. Sensor identifiers and site references are opaque. The contract does not include patient identifiers, participant records, genomic data, medical histories or free-form personal notes. The default transport/storage policy is local-only; export requires a separate explicit human approval.

The schema validates structure, not sensor correctness, calibration quality, environmental safety or equipment certification. Hardware values require provenance and independent metrology. A schema-valid report is not an alarm or an authorization to act.

## Verification boundary

This PR adds a JSON Schema, declarative contract and synthetic example. It does not add a new sensor runtime or claim physical hardware support. Any future native collection mechanism must be implemented under the Pytyliki language/ABI policy, preserve read-only capability boundaries and include hardware-in-the-loop evidence before it is described as implemented.
