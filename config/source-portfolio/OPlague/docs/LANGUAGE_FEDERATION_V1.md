# OPlague language federation profile v1

OPLAG is the declarative platform-manifest language hosted by the existing OPlague inspection workbench. It is not the workbench's Python implementation. The machine-readable maturity and interface profile is in federation/language-profile.v1.json; the shared profile schema is mirrored here for offline validation.

The OPLAG source compiler is a bootstrap static frontend only. It parses bounded declarations and emits oplag.manifest.v1; it never executes a resource, loads a DLL, installs a driver, performs hardware writes or accesses the network. Existing OPlague INF, ZIP, UDRV, PE and device-inventory inspectors remain separate bounded components.
