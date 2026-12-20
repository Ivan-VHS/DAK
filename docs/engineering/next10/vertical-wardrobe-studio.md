# Moi — NEXT-10

**Repository:** Ivan-VHS/DAK  
**Project path:** projects/vertical-wardrobe/  
**Outcome:** retain the original local 2D wardrobe studio and add an optional, local-only pose/segmentation/AI try-on path without claiming physical fabric simulation.

## Known / Inferred / Unknown

- **Known:** the existing fitting canvas, ten original apparel modules, custom garment import, layer controls, 100-rule wear code, session builds and PNG export are preserved.
- **Known:** a loopback API contract, explicit photo-use/adult/local-consent gates, bounded image decoding, pose/segmentation preview adapter and VTON invocation path have been added.
- **Inferred:** pose keypoints and semantic segmentation can improve visual garment placement and assist generative try-on.
- **Unknown:** model-weight download, actual GPU/CPU inference, generation quality on user images, device performance and commercial use with the current parser.
- **License gate:** the current FASHN Human Parser inherits NVIDIA SegFormer terms restricted to permitted non-commercial research/evaluation use. A commercial release must replace this provider with a separately licensed model.

## Rolling horizon

| # | Next outcome | Acceptance gate | Risk / contingency | Confidence | State |
|---|---|---|---|---|---|
| 1 | Replace Human Parser with a commercially compatible segmentation provider | Legal terms and model card reviewed; regression suite passes | Keep the current provider research-only and disabled unless permitted | High | Predicted |
| 2 | Verify model install on a declared Windows/Linux target | Reproducible package install and weight/cache manifest | Offer CPU fallback only as opt-in | Medium | Predicted |
| 3 | Run real pose and segmentation inference on sample images | Store redacted test evidence and check masks/keypoints | If model cannot load offline, preserve manual mode | Medium | Predicted |
| 4 | Run real tops/bottoms/one-piece generation | Human-reviewed quality matrix and failure fixtures | Clearly label artifacts and unreliable details | Medium | Predicted |
| 5 | Add garment-specific pose anchoring to the manual canvas | Overlay anchor regression tests; no mutation of source photos | Keep manual transforms as user override | Medium | Predicted |
| 6 | Add multi-item outfit workflow | Each generation step keeps provenance and clear reset/undo | Avoid uncontrolled recursive image degradation | Medium | Predicted |
| 7 | Benchmark GPU memory, latency and CPU fallback | Measurements tied to exact hardware/model revision | Show unavailable, not green, if no device evidence | Low | Predicted |
| 8 | Add explicit retention and deletion tests for image buffers | No disk writes; URL/object cleanup and memory lifecycle checks | Keep outputs session-only unless user exports | High | Predicted |
| 9 | Add alternative provider adapter contract | Provider-neutral request/output schema and contract tests | Keep model weights out of source control | Medium | Predicted |
| 10 | Qualify a redistributable AI package | Licence, provenance, SBOM, offline install and release checks | Do not ship research-only parser weights | Low | Predicted |

## Implementation evidence in this branch

- Manual 2D fitting remains the fallback and existing wardrobe workflow.
- Optional local API routes: health, pose/segmentation analysis and one-category try-on.
- Service binds only to 127.0.0.1; configured browser origins are exact local origins.
- Inputs are bounded by MIME, signature, byte size, image side and pixel-area checks; EXIF is normalised and photos are not persisted by the service.
- Every image request requires local processing consent, adult-subject confirmation and photo-use rights confirmation.
- C11 native request metadata/category validation and Python API contract tests are included.

## Not verified

No model weights were downloaded during this change. Live inference, GPU/CPU performance, generated-image quality, native desktop packaging of the Python service and commercial parser licensing remain unverified. Do not describe these as production-qualified until those gates pass.
