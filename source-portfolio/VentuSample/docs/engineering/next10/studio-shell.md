# NEXT-10 — VentuSample studio shell

| Stage / outcome | Dependency and reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1. Inspect VentuSample ownership and audio pipeline maturity | Prevent domain migration | Shell pages align with offline rendering and pack workflows | Product modules may have more views | High | Verified |
| 2. Add Reaper studio navigation contract | General orchestration belongs to Reaper | Project, sample, preset and render pages route explicitly | No GUI renderer is added here | High | Ready |
| 3. Separate preview from render operations | Rendering creates output | Preview remains inert; render needs confirmation | Host must validate output paths | High | Ready |
| 4. Keep real-time audio and device capture out of scope | Preserve offline product boundary | Shell policy returns false for both | Future real-time product requires separate architecture | High | Ready |
| 5. Add regression fixtures | Protect audio domain maturity | All pages and safety gates tested | Reaper runtime not locally available | Medium | Ready |
| 6. Run Reaper reference runtime checks | Validate syntax and behavior | CI or connected checkout passes tests | Network/DNS blocked in current runner | Medium | Blocked |
| 7. Bind render and preset panels to shell decisions | Needed for actual UI behavior | Host consumes typed decisions, not duplicated logic | Existing host interface may be absent | Medium | Predicted |
| 8. Validate render queue recovery | Offline work must be resumable and deterministic | Cancellation/retry fixtures preserve project state | Requires renderer evidence | Medium | Predicted |
| 9. Review accessibility and long-running feedback | Render operations can be lengthy | Keyboard, progress and cancel tests pass | Needs native screenshots | Low | Predicted |
| 10. Promote studio-shell integration maturity | Final gate | CI, render tests and host UI evidence attached | Keep current domain claims unchanged | High | Predicted |

## Known / Inferred / Unknown
- **Known:** VentuSample owns offline audio/DSP and has established Reaper/Pytyliki routing boundaries.
- **Inferred:** A Reaper shell contract can organize application workflows while VentuSample retains audio algorithms.
- **Unknown:** Whether a native desktop GUI is currently wired to a shared Reaper shell runtime; this change does not claim it is.
