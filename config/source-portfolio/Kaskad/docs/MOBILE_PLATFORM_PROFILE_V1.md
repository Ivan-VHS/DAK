# Mobile Platform Profile v1

## Product boundary

Kaskad is a mathematical research corpus with a responsive editorial website, not a native mobile application. Its mobile deliverable is the research-reading and evidence-navigation experience at `site/`. The K3 C library can be consumed by other native products, but that does not make the Kaskad site a mobile app.

## Verified implementation baseline

- The site has a viewport meta tag and responsive breakpoints at 1120, 820 and 560 pixels.
- The existing CSS includes a mobile menu, 44-pixel touch target styling, reduced-motion handling and forced-colors support.
- Existing visual-system tests check responsive and accessibility tokens.
- The DAK Android native integration separately vendors a bounded K3 C implementation; Kaskad itself does not currently publish an Android/iOS package.
- The existing source preview is not a mobile binary release.

## Strengthening priorities

1. Preserve semantic HTML and keep all mathematical notation readable at 320 CSS pixels and 200% text zoom.
2. Ensure tables, equations, diagrams and source citations have horizontal-scroll or stacked alternatives without hiding assumptions.
3. Keep navigation, search, reference links and review-state controls usable by touch and keyboard.
4. Verify mobile menu keyboard dismissal, focus restoration and screen-reader state.
5. Keep reduced-motion, forced-colors and high-contrast fallbacks as first-class behavior.
6. Add a small-screen visual regression suite and test real mobile browsers before publication.

## Build and release gates

- Site: HTML/CSS contract tests, link validation, accessibility checks and responsive screenshot review at 320 / 390 / 768 / 1024 pixels.
- Research data: existing mathematical and evidence tests must pass; site publication must point to the same reviewed commit.
- Native SDK: publish only from a separate, versioned K3 ABI contract with platform build evidence.
- No Android APK, iOS IPA or native mobile app release is implied by the responsive site build.

## Not claimed

Responsive CSS is not native application support. A future native reader must preserve Kaskad's premise/evidence distinctions and never flatten conjectures into theorems.
