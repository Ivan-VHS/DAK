# OPlague Imperial Noir & Glass — product adaptation v1

**Status:** product-local visual contract  
**Scope:** OPlague Workbench (Tk), the compiled Slint desktop surface, and the public product site.  
**Palette authority:** the five OPlague colors explicitly selected for this product.  
**Non-goal:** changing inspection behavior, device state, package parsing, evidence semantics, APIs or the repository-wide palette.

## 1. OPlague color roles

| Token | Hex | Approved role |
|---|---|---|
| Imperial Blue | #0A2463 | Opaque application canvas, shell and structural background |
| Strawberry Red | #FB3640 | Fault marker, error icon, or semantic outline; never a text-bearing fill |
| Charcoal | #605F5E | Opaque panels, navigation, cards, editor and platform fallback |
| Cerulean | #247BA0 | Restrained edge signal, focus-adjacent graphic and non-text decoration |
| Alabaster Grey | #E2E2E2 | Body and heading text, primary control surface, readable borders and focus |

This is a product-specific palette exception. The shared IVHS Triad 22 remains unchanged and remains the default for every other product. The legacy persisted theme key DAK is retained for compatibility; it does not define OPlague's current color identity.

## 2. Contrast and semantic color

Contrast was evaluated using the WCAG relative-luminance formula. Alabaster on Imperial Blue is approximately **11.2:1**; Alabaster on Charcoal is approximately **4.9:1**. These are the approved text combinations.

Strawberry Red on Charcoal is approximately **1.7:1**, and Alabaster on Strawberry Red approximately **2.8:1**. Cerulean on Charcoal is approximately **1.3:1**. Therefore:

- Never place body, metadata, button or small status text on Strawberry Red or Cerulean.
- Never use Strawberry Red or Cerulean as small-text foreground on Charcoal.
- Use Alabaster text with a separate red glyph/border and an explicit error label.
- Use Cerulean only as a non-text graphic where its contrast against the underlying surface is at least 3:1; it is not a general-purpose focus ring on Charcoal.
- Keyboard focus on both Imperial Blue and Charcoal uses an Alabaster outline (at least 3:1).
- Selection uses an Alabaster surface with Imperial Blue text. State must also be explicit in text or shape; color alone is not enough.

Warning and error may share the Strawberry Red hue, but remain distinguishable through their label, icon shape and message. The palette does not authorize recoloring measured hardware values, device identity, package findings or severity data.

## 3. Material hierarchy

The visual depth is deliberately bounded and tied to existing application surfaces:

| Level | Material | OPlague treatment |
|---|---|---|
| 0 — Void | Base canvas | Solid Imperial Blue. No texture behind precision data. |
| 1 — Foundation | App shell and navigation | Charcoal panels. Tk may request Windows DWM Mica for the top-level window only; unsupported hosts remain opaque. |
| 2 — Active plane | Device tables, evidence, editors and work area | Opaque Charcoal with Alabaster content and visible borders. Clarity outranks blur. |
| 3 — Ephemeral overlay | Real dialogs, menus and transient feedback | Use a distinct elevated surface only when an actual overlay exists. Do not invent decorative overlays or simulate unavailable states. |

The compiled Slint surface and native Tk widgets do not receive a fake per-widget blur. The website may use a restrained backdrop blur on its sticky navigation and selected cards, with a solid Charcoal fallback. This is progressive enhancement, not a functional dependency.

Depth comes from a small, finite hierarchy of canvas, shell, navigation, work surface, cards, state markers and actual transient overlays. No free-running parallax, random reflections, chromatic aberration, animated grain or perpetual motion is used in inspection workflows.

## 4. Surface and interaction rules

- Keep the existing 8px spacing rhythm, 44px interactive target minimum, and visible keyboard focus.
- Primary actions use Alabaster fill and Imperial Blue text. Secondary actions use Charcoal with Alabaster text and a restrained edge.
- Diagnostic/error actions keep their normal readable surface; Strawberry Red is limited to the marker or border.
- Dense inventory, package and evidence views remain opaque. Glass must never reduce text clarity or obscure provenance.
- Use locally available UI fonts with platform fallbacks. Avoid downloading fonts at runtime.
- Preserve the existing empty, partial, stale, unsupported and failure states. Styling must not make unknown telemetry appear healthy or complete.

## 5. Motion and performance

Reuse the existing bounded motion and preference implementation in ui_motion.py. Keep hover/focus and pane transitions within the existing 80–240ms ranges; context transitions stay within 260–380ms. Reduced Motion removes spatial travel and limits any retained fade to 80ms. Eco mode suppresses nonessential visual work.

Animate only presentation properties. Never couple UI motion to inventory collection, parsing, hashes, evidence ordering, hardware access or device lifecycle. If a platform cannot provide a material effect efficiently, use the opaque fallback.

## 6. Platform application map

- **Tk Workbench:** apply semantic palette tokens to ttk and classic Tk; retain the top-level Windows Mica request and its existing opaque non-Windows fallback.
- **Slint desktop:** use the five colors in the compiled apps/desktop/ui/app.slint; keep its cards and data panels opaque.
- **Website:** use CSS custom properties, a restrained sticky-header/card blur, keyboard-visible focus and a no-filter fallback.
- **Product catalogue and repository art:** use Imperial Blue as the base identity and Alabaster for readable text, with Cerulean and Strawberry Red as sparse graphic signals.

## 7. Acceptance and evidence

A palette change is acceptable only when semantic token tests pass, every text-bearing foreground/background pair meets 4.5:1, keyboard focus boundaries meet 3:1 on their actual surface, and existing application behavior remains unchanged. The Rust/Slint build must compile the actual apps/desktop/ui/app.slint file. Python theme tests must preserve legacy settings and the native Mica fallback.

Manual Windows Mica, multi-monitor DPI, screen-reader, keyboard-only and 200% scaling review remains a platform qualification task unless separately recorded with current target evidence.
