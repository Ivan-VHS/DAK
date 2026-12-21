# DAK Modular Driver Fabric v1

DAK owns final admission. The OPlague composer proposes a deterministic set of
verified reusable components; DAK rechecks each component against its own ABI,
architecture, bus, trust and capability requirements.

The C11 library in `kernel/drivers/driver_fabric.c` is a bounded, host-testable
metadata admission primitive. It does not allocate kernel memory, map payloads,
touch PCI configuration space, route interrupts, start DMA, or load modules.
The existing Reaper runtime remains a separate lifecycle policy layer.

Build and test:
```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --target dak_driver_fabric_tests
ctest --test-dir build -R dak-driver-fabric --output-on-failure
```

The SHA-256 field is syntax-checked here; cryptographic verification and signer
trust must be supplied by the platform trust service. A metadata pass is not
a signature verification result or hardware compatibility certification.
