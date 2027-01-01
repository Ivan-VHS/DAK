# IVHS Chromatic Shell v1

**Status:** Reaper reference contract and CSS adapter implemented; CI verification pending.  
**Scope:** Kaskad's editorial research shell.  
**Source of truth:** immutable 22-token anchor set in `design-system/ivhs-color-system-v1.json`.

## Boundary decisions

Kaskad remains a mathematics-first, documentation-first research corpus. This implementation owns appearance descriptors and shell policy only; it does not change definitions, axioms, claims, proofs, citations, notation or epistemic status.

The repository has no `.ka` parser, compiler or runtime. A new unexecutable language file would create a false implementation claim, so the KA-shaped profile is represented by the versioned Reaper descriptor `export_shell_descriptor`. Kaskad's approved browser surface is semantic HTML/CSS; a full C17 UI backend is not part of its declared binding. The export is data-only and host-neutral so a future verified adapter can consume it without claiming that a C17 backend exists today.

## Chromatic basis

The 22 canonical tokens are transformed to OKLCH coordinates from the unchanged v1 JSON anchors. The new generator has no HEX or encoded-RGB color literals. Encoded sRGB values are not stored as the palette basis; RGB is computed in linear light only for gamut and contrast verification.

For OKLCH \((L,C,h)\), with \(a=C\cos(h)\) and \(b=C\sin(h)\), the inverse OKLab transform is:

\[
\begin{aligned}
l' &= L + 0.3963377774a + 0.2158037573b\\
m' &= L - 0.1055613458a - 0.0638541728b\\
s' &= L - 0.0894841775a - 1.2914855480b
\end{aligned}
\]

Cube \(l',m',s'\), then apply the linear-sRGB inverse matrix. The trigonometric helper reduces hue to \([-\pi,\pi]\) and uses eight deterministic Taylor terms; its analytic approximation bound on this interval is below \(1.4\times10^{-7}\). Out-of-gamut colors are compressed by a fixed 20-iteration chroma bisection against strict linear-sRGB bounds. Lightness and hue remain invariant; only chroma is reduced. Because sRGB is contained in Display-P3, the accepted output is also within Display-P3.

The generated set contains exactly 22 anchors. Derived harmony is kept in a separate expansion and never mutates the canonical basis.

## Harmony and stability

`adjudicate_harmony` derives a counterpoint at a 90-degree OKLab chromatic-axis rotation and checks the dot product against a bounded numerical tolerance. This is a geometric relation in the a/b plane, not a claim that every palette pair is aesthetically optimal.

`verify_lyapunov_contraction` checks a declared scalar potential \(V(x)=(x-x^*)^2\) across a supplied finite transition and accepts only \(V(x_{n+1}) \leq \rho V(x_n)\), \(0 \leq \rho < 1\). This is a checkable contraction obligation for the declared step, not a universal proof of convergence for arbitrary future theme generators.

The spectral functions create bounded analytic Lorentzian control envelopes over 380–730 nm. They are deterministic spectral descriptors, not measured reflectance/emission curves and not a CIE standard-observer colorimetric conversion. A physically based spectral renderer still requires measured spectral data and a declared observer/illuminant.

## Contrast and accessibility

- WCAG relative luminance is evaluated from computed linear-sRGB channels.
- Normal text roles meet 4.5:1; focus indicators meet at least 3:1. Large-text roles may use the 3:1 threshold where the host role declaration permits it.
- The additional APCA check uses the 0.0.98G-4g base constants as a supplementary readability projection. The role screen uses the published comparison points 16 px / 400 weight → 90 Lc, 18 px / 400 → 75 Lc, and 24 px / 600 → 60 Lc for the body/display roles tested. These are comparison values, **not conformance levels**; the full APCA method uses font-size/weight lookup tables and spatial-frequency considerations. APCA is not a WCAG 2.2 AA replacement and is reported independently.
- APCA reference: [APCA implementation overview and 0.0.98G-4g constants](https://git.apcacontrast.com/documentation/README.html). APCA guidance distinguishes polarity and uses a font-size/weight lookup, so the certificate reports APCA separately from WCAG.

## Kontexa materials

The context vector is immutable input: theme, minimum/maximum backdrop luminance, spatial frequency, z-index, GPU availability, high-contrast preference, reduced-motion preference, monochrome output and requested alpha.

`seal_glass_luminance` solves for the minimum alpha that preserves 4.5:1 text contrast against the worst backdrop endpoint. If requested transparency fails, the solver increases opacity by a bounded 20-step search. High-contrast, monochrome and no-GPU contexts force an opaque surface and disable blur/refraction. Reduced motion returns zero-duration transitions.

The browser adapter applies glass only to transient chrome (the site header). It consumes host-applied `--kontexa-alpha` and `--kontexa-blur` custom properties, with conservative fallbacks; the Reaper descriptor remains the source of computed context values. Formula, evidence and research panels stay opaque so blur and backdrop texture cannot weaken scientific reading. The current static site does not run a client-side Kontexa controller, so automatic live context injection is an adapter seam rather than a claimed deployed runtime.

## Geometry, typography and motion

The geometry descriptor preserves the established 4 px spacing base, 44 px minimum target, 2 px focus ring and existing 10/16/20 px control/card/window radii. Motion tiers are derived from an 80 ms base multiplied by powers of \(\varphi\); reduced-motion outputs are exactly zero. Typography weight is computed from declared information density.

## Shell contract and certificate

Reaper exposes pure descriptors for the root window, title bar, sidebar, content area, modal, toast, context menu, input, button, progress and focus ring. States include normal, hover, pressed, selected, disabled, focus, loading, error, warning, empty, stale, unavailable, partial, failed and success.

The shell DAG is fixed as basis → transforms → materials/geometry → components → states → verification → export. Every declared edge points forward in this order.

`export_chromatic_certificate` returns tokens, verification vector, harmony and material descriptors. Its numeric fingerprint is a deterministic change detector, **not a cryptographic digest**. CI computes SHA-256 over the reviewed source artifacts. Neither the certificate nor a passing test is a mathematical proof of any Kaskad research claim.

## Verification

The Reaper workflow runs source checks, executes `tests/chromatic_shell_v1.rpr`, and produces a SHA-256 manifest for the Reaper module, fixture and CSS adapter. Existing `validate_palette.py`, IVHS v1 JSON, QSS and Kaskad visual-system contracts remain unchanged.
