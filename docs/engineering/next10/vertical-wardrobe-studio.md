# Vertical Wardrobe Studio — NEXT-10

**Repository:** Ivan-VHS/DAK  
**Outcome:** one local-first MORA fitting application with ten original garments, a 100-rule wear code and PNG export.

## Known / Inferred / Unknown
- **Known:** MORA is a browser host preview; user-selected images are untrusted inputs; this project must not claim native kernel services.
- **Inferred:** manual 2D placement is useful before pose estimation is available.
- **Unknown:** no verified pose-landmark, human-segmentation or cloth-warping runtime is connected to the app.

| # | Stage | Acceptance gate | Risk / fallback | Confidence | State |
|---|---|---|---|---|---|
| 1 | Define photo, consent and local-processing boundaries | Formats, byte/dimension ceilings and subject permission explicit | Reject unsupported formats | High | Done |
| 2 | Add standalone MORA application | Direct URL and shell entry open the same page | Dedicated iframe viewport | High | Implemented |
| 3 | Deliver ten original garments | Ten catalogue records and vector previews | Label drawings as mockups | High | Implemented |
| 4 | Import a person photo locally | Supported formats and bounds checked | Revoke replaced object URLs | High | Implemented |
| 5 | Compose garment overlays | Drag, select, scale, rotate, reorder, remove | Manual 2D only | High | Implemented |
| 6 | Add wear-code review | 100 rules and live checks | Future garment-specific exceptions | Medium | Implemented |
| 7 | Add native image metadata contract | Strict C11 build and negative tests | Not an image decoder | High | Implemented |
| 8 | Save session builds and export PNG | Session restore and local composite export | Custom uploaded assets not embedded in saved metadata | High | Implemented |
| 9 | Integrate into DAK catalogue and docs | MORA sidebar, command search, app catalog and README | Do not imply native packaging | High | In progress |
| 10 | Add pose-aware fitting later | On-device landmarks, segmentation, warping and privacy tests | Model/runtime availability unverified | Low | Predicted |

No automatic pose inference or photorealistic generation is claimed by the first version. Record exact commands and outcomes after browser and native tests run.
