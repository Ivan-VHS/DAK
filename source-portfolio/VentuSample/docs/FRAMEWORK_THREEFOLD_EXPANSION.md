# Three-layer framework expansion

VentuSample's C++20 framework scale core adds three reusable layers around declarative DSP/plugin capabilities: contract validation, dependency-first composition with output/time/effect budgets, and runtime health evidence. It is a planner, not a dynamic library loader or device-control API. Existing built-in plugins and the DSP runtime keep their ownership and dispatch boundaries.

Build with CMake and run the `ventusample-framework-scale3` CTest.
