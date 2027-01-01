# DAK product workspace

This repository contains two first-class operating-system products. They share one Git history and integration point, but they do not share a platform implementation or release identity.

| Product | Form factor | Primary platform lane | Product-owned source |
|---|---|---|---|
| **DAK OS** | Desktop, laptop and workstation | x86_64 kernel, native desktop session and Mora | `src/kernel/`, `src/DAK/`, `src/native/desktop/`, `src/desktop-native/` |
| **DAK Anthem** | Smartphone and tablet | Mobile OS foundation, ARM64/device bring-up and mobile system services | `src/mobile-dak/`, `src/mobile-os/`, `src/mobile/` |

## Product roots

- [DAK OS](dak-os/README.md) — product boundary, implementation map and desktop development gates.
- [DAK Anthem](dak-anthem/README.md) — mobile operating-system boundary, implementation map and device/release gates.
- [Shared components policy](shared/README.md) — what may be common and how a cross-product contract is admitted.
- [Versioned boundary contract](shared/contracts/product-boundary.v1.json) — machine-readable source ownership and the recorded legacy dependency.

These roots are the product-level entry points. Existing implementation remains in its current source directories; this change does not copy large source trees or pretend that a documentation directory is itself an operating-system implementation.

## Parallel development model

DAK OS and DAK Anthem are developed at the same time, with independent work and validation lanes:

1. Use product-scoped branches: `work/dak-os/<topic>` and `work/dak-anthem/<topic>`.
2. Keep platform code, build outputs, tests, device profiles, signing and release artifacts inside the owning product lane.
3. Run the DAK OS and DAK Anthem CI jobs independently and concurrently. A failure in one lane must remain visible and must not silently skip the other.
4. A change to a shared contract runs both lanes.
5. A cross-product dependency must use a versioned interface under the shared-component policy. Do not import another product's UI, boot chain, drivers, device profile or private implementation.
6. Publish separately versioned release streams: `dak-os-vX.Y.Z` and `dak-anthem-vX.Y.Z`. Never bundle the two products into one indistinguishable release.

## Integration rule

The default branch is the monorepo integration point, not a reason to merge the two systems into one runtime. Each product must remain independently buildable, testable and releasable. Shared code is permitted only when its ownership, ABI, compatibility policy and tests are explicit.
