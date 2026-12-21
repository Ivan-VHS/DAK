# Kavun Vision Search v1

**Owner:** DAK / Kavun  
**Surface:** Mora photo viewer  
**Status:** Native search-policy core implemented; production viewer and live provider adapter pending  
**Reference:** User-supplied visual reference showing a small image preview overlapping the main image

## Purpose

Kavun Vision Search lets a user inspect visually similar images from the Internet without leaving the photo viewer. The selected local photograph remains the primary canvas. A compact floating result card overlaps one edge of that canvas and displays the strongest valid match as soon as a configured provider returns it.

This is a viewer mode, not a separate gallery or browser window.

## Viewer interaction

1. The user opens a local photograph in Kavun.
2. With **Similar image search** enabled, Kavun prepares a local search description and/or a sanitized preview according to the user's saved privacy permissions.
3. A small floating card appears over the main photograph. It shows a loading state first, then the best returned image, its source domain and an indication that it is a web result.
4. The card can be dismissed, collapsed, repositioned, pinned or expanded into a results strip. Opening a source page is always a user action.
5. The main photograph remains visible and unchanged throughout the search.

### Visual rules

- Main photograph: full viewer canvas; never replaced by a search result.
- Result card: approximately 20–28% of the available image width on desktop, with a bounded height and the result's natural aspect ratio.
- Placement: default to the right edge with a slight overlap, matching the supplied reference. The user can move it to another corner or collapse it.
- Appearance: thin DAK-yellow outline, restrained shadow and opaque enough surface for readable controls. Do not add a large permanent sidebar.
- Mobile: dock the card above the viewer toolbar or in the lower corner; never cover primary navigation or the main subject by default.
- Accessibility: keyboard-dismissable, visible focus, announced loading/result status, minimum 44 px controls and reduced-motion support.

## Search states

| State | Overlay content |
|---|---|
| Ready / disabled | Small search affordance; no request is sent |
| Preparing | Progress indicator and “Preparing local preview” |
| Searching | “Searching the web” with a cancel action |
| Match | One best-match image, source domain, similarity indicator if supplied by provider |
| More results | Expandable strip/list with remaining candidates |
| No match | “No similar images found”; keep the original photograph untouched |
| Offline / permission denied | Explain that network search is disabled; offer local-only operation |
| Provider error | Short error and retry action; never replace the photo with an error screen |

Do not invent candidate images, provider identities, similarity values or source attribution. Only display a match returned by a configured provider and accepted by the native validation boundary.

## Privacy and permission model

The feature is local-first and fails closed.

- Network search is disabled by default and requires a separate user setting.
- Text-only search may use a locally generated caption or user-provided tags. It requires network permission but does not upload the photo.
- Reverse-image search requires a second, explicit permission to transmit a derived preview.
- The derived preview must be resized locally, have EXIF and GPS metadata stripped, and be sent only to the selected provider. The original file and its original bytes are never sent by the Kavun core. The current C policy core does not parse image metadata; the viewer/provider adapter must only set `sanitized_preview_available` after it has performed and verified this preparation.
- The UI must disclose the provider before the first upload and make the permission revocable.
- Search can be cancelled. Temporary preview data must be discarded after the request or cancellation unless the user explicitly saves it.
- Provider results are untrusted remote content: do not execute scripts, open embedded documents, or auto-navigate to a source page.
- Result images are fetched through a bounded image loader that rejects unsupported schemes, limits byte size and validates the decoded image before display.

## Native contract

The provider-independent C core is under:

- `include/dak/kavun/vision_search.h`
- `native/kavun/vision_search.c`
- `native/kavun/tests/test_vision_search.c`

The core performs two jobs:

1. Resolve the permitted query mode from explicit user preferences.
2. Validate and stably rank bounded candidate metadata returned by a future provider adapter.

It does not perform network I/O, generate image captions, run a vision model, parse EXIF, or claim that an Internet provider is connected. The sanitized-preview readiness flag is an adapter contract, not a byte-level metadata audit.

### Query-mode decision

| Auto on open | Network permission | Derived-preview permission | Local description | Plan |
|---|---|---|---|---|
| Off | Any | Any | Any | Disabled |
| On | Off | Any | Any | Disabled |
| On | On | On | Prepared sanitized preview | Reverse-image request using a derived preview |
| On | On | Off | Available | Text query only |
| On | On | On | Preview not ready, description available | Text query only until the sanitized preview is ready |
| On | On | Off | Missing | Disabled |

The plan always keeps the original photograph local. Reverse-image mode is not selected until the trusted adapter reports a sanitized derived preview as ready; the future adapter must prove that its thumbnail/metadata-scrubbing path is real before upload integration is accepted. No fallback may silently upgrade a text query to an image upload.

### Candidate contract

A candidate is accepted only when it has a bounded provider identifier, a non-empty bounded title, HTTPS image and source URLs, and a similarity value in the provider-neutral range 0–1000 permille. Candidate arrays are bounded and ranked by descending similarity. Equal scores retain their input order.

A validated URL is not a guarantee that a remote site is trustworthy. The UI must retain source attribution and use the platform's normal external-link confirmation policy.

## Integration boundary

The current Mora Kavun panel is a demo album, and the current native Mora executable is an application catalogue. Neither is a production photo viewer. The repository also has no selected reverse-image provider adapter or configured provider credentials.

Accordingly, this change delivers the native policy/validation core and an explicit viewer contract. A later integration stage must connect a real Kavun viewer and a provider adapter before live Internet images can be shown. Do not label the feature fully operational until that stage is verified.
