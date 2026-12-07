# DAK Mobile OS native policy core

This C11 library contains platform-independent policy decisions for the 13 DAK Mobile OS features. It has no Android dependency and performs no filesystem, radio, sensor, network, UI or privileged operation.

Platform services must:
1. collect observations through granted platform APIs;
2. validate provenance, units, timestamp and permissions;
3. normalize input into the versioned C structs;
4. call the policy core;
5. enforce the result through a separate capability-checked adapter;
6. record decision evidence without collecting sensitive payloads.

See the root [DAK Mobile OS README](../README.md) for build commands. The CMake target uses strict warnings as errors and host regression tests.
