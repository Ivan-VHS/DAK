# Three-layer framework expansion

The existing 43-entry framework catalogue remains the bounded ownership registry. This branch adds a separate reusable C11 scale core so each registered or future framework can be checked in three dimensions: typed identity/semantic-version/dependency/capability contracts, deterministic dependency-first composition, and caller-owned runtime health evidence. The core is additive and does not promote `planned`, `peer` or `in-review` catalogue entries to implemented status.

Build and test with `cmake -S . -B build -DBUILD_TESTING=ON`, `cmake --build build`, then `ctest --test-dir build -R ivhs-framework-scale3-contracts --output-on-failure`.
