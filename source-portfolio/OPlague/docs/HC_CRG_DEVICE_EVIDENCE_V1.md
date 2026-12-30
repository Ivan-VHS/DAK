# HC-CRG Device Evidence Contract v1

**Owner:** OPlague  
**Status:** read-only evidence schema and synthetic example  
**Schema:** [hc-crg-device-evidence.v1.schema.json](../schemas/hc-crg-device-evidence.v1.schema.json)

## Scope

OPlague contributes a narrow hardware assurance lane: inspect the sensor gateway, environmental monitor, power monitor and their firmware/driver package metadata before those devices are considered for a facility telemetry network.

The output is evidence, not certification. Hardware-ID matching is a candidate relationship; a signature status is only the result of the available metadata check; a SHA-256 digest detects byte changes but does not prove the publisher or device is trustworthy. A valid JSON record does not prove sensor calibration, metrology, functional safety or suitability for medical use.

## Read-only invariant

The contract requires:
- inspection mode to be read_only;
- an empty actions_performed list;
- no driver install, load, mutation or rollback;
- no firmware write or update;
- no device-state modification;
- no remote-control enablement.

OPlague may inspect package metadata and selected files under its existing local inspection permissions. It must not use this HC-CRG adapter to install, load, disable, update or roll back a driver; program firmware; change device configuration; or issue commands to a facility.

## Evidence and privacy

Use opaque device references and repository-local artifact references. Do not include participant identity, medical records, genomic data, access credentials, exact facility addresses or unnecessary telemetry payloads. Keep full device package files under the existing evidence retention/access policy rather than copying them into public reports.

## Relationship to CLife Evidence Pod

The existing CLife Evidence Pod preserves software inspection artifacts and checkpoints. It does not preserve biological samples, device state or people. This HC-CRG contract reuses the evidence discipline but remains a distinct read-only device inventory format.

## Verification boundary

The included example is synthetic. Schema conformance checks field shape and prohibited actions only; it does not certify a physical device. Any future hardware evidence must carry source provenance, tool version, observation time and independent review where the risk warrants it.
