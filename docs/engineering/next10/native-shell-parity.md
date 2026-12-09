# Native shell parity — DAK

## Outcome

Move real DAK Desktop/Mora shell settings interchange into the Qt Widgets host without loading HTML/JavaScript. Keep preference data separate from OS authority: a stored profile is not a capability grant and does not enable privileged operations.

## Known / Inferred / Unknown

- **Known:** `desktop-native` is a Qt 6 Widgets host; `NativeApps::showSettings` currently exposes accent and reduced-motion settings. DAK's web shell already has settings backup/restore controls.
- **Inferred:** native preference interchange should be versioned and reject malformed records before changing controls.
- **Unknown:** the complete Mora browser app catalogue cannot be considered ported merely because a preference format is shared. Each app service needs its own native implementation and acceptance tests.

## Ten-stage rolling horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / confidence | Status |
|---:|---|---|---|---|
| 1 | Add a C11 v1 preference validator and Qt import/export controls | Unit tests cover defaults, valid flags, unknown flags, versions and enum bounds; malformed imports leave UI unchanged | Low risk / High | In progress |
| 2 | Persist and apply native accessibility/theme settings at shell startup | Qt smoke test proves each preference changes a visible shell property | Qt startup integration / Medium | Ready |
| 3 | Port command palette actions and app-context commands | Every visible command dispatches to an allowlisted native action | Catalogue drift / Medium | Predicted |
| 4 | Port pinned apps and dock behavior | Persisted pin order round-trips and dock reflects it | Existing catalogue identity changes / Medium | Predicted |
| 5 | Port workspace profiles and focus behavior | Profile transitions are deterministic and settings survive restart | Host-vs-kernel boundary / Medium | Predicted |
| 6 | Port file, archive and provenance actions | Native services use bounded path/file APIs and pass adversarial-path tests | Platform differences / Medium | Predicted |
| 7 | Port newsroom and feeds as a native read-only view | Feed parsing, freshness and URL handling use a native network policy | Network and content trust / Low | Predicted |
| 8 | Port mobile shell contracts to Android-native surfaces | Kotlin/JNI/native tests pass on declared Android targets | Device/build availability / Low | Predicted |
| 9 | Reconcile every Mora catalogue item against a native service | Registry has no unexplained browser-only action or false ready state | Catalogue scope / Medium | Predicted |
| 10 | Close parity gaps and publish evidence | CI, desktop smoke, unit tests and per-feature maturity table agree | Requires all prior stages / Medium | Predicted |

## Verification for this slice

- C11 preference contract tests are added to CTest.
- Full Qt build and CI results are pending the pull-request workflow; no local build is claimed.
