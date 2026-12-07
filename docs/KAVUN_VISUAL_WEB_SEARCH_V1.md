# Kavun Visual Web Search v1

**Feature ID:** \`dak.kavun.visual-web-search.v1\`  
**Application:** Kavun  
**Status:** partial implementation — C11 request/response core and CTest coverage are added; the native gallery overlay, asynchronous HTTP adapter and credential-vault integration are not yet connected.

## User experience

Kavun gains a viewer mode named **Поиск фото**. It is off by default and is enabled from the photo viewer toolbar.

When the user enables the mode, Kavun explains that a prepared copy of the currently selected photo will be sent to the configured visual-search provider. The original library file is never modified. After explicit consent, the current image is searched; while the mode remains active, changing the selected photo starts a new search for that photo. Turning the mode off cancels pending work where supported and clears the transient result card.

The primary result appears immediately beside the displayed photo in a compact floating card. The card slightly overlaps the photo's right edge rather than taking a permanent column or resizing the image canvas.

### Overlay layout

- Default card width: 224–256 px; compact height: 250–300 px.
- Position: upper-right edge of the photo canvas, with a small 16–20 px overlap.
- Main content: one large thumbnail of the best visually similar image, a short match label, and the image host/domain.
- Secondary actions: open source, show next result, pin/unpin, and close.
- The photo remains the visual focus; the card must not cover its center or essential controls.
- On narrow windows, move the card to a bottom-corner overlay; if the photo cannot remain legible, dock the card below the image.
- The card uses the current warm editorial Mora language: linen/ivory surfaces, espresso text, cocoa structure, taupe/sand/champagne materials, and restrained burgundy/clay accents. Avoid bright gradients and excessive chrome.

### States

1. **Off** — no network activity and no remote thumbnail.
2. **Consent** — explain provider, data sent and the one-session behavior before the first request.
3. **Searching** — show a quiet progress state without blocking photo navigation.
4. **Found** — show the best visual match and allow cycling through the bounded result list.
5. **No results** — keep the photo open and show a calm empty state.
6. **Unavailable** — explain missing credentials, offline state, timeout, provider rejection or unsupported file format without discarding the local photo.

Search requests must be asynchronous from the UI perspective. A slow provider must never freeze photo navigation or the desktop.

## Provider contract

The initial provider is Google Cloud Vision Web Detection:

- Endpoint: \`POST https://vision.googleapis.com/v1/images:annotate\`
- Feature: \`WEB_DETECTION\`
- Input: a user-approved, resized, metadata-stripped JPEG or PNG copy.
- Authentication: short-lived OAuth bearer token obtained from the configured host credential provider. No key or token may be embedded in source, the app catalogue, logs or browser storage.
- Output order: \`visuallySimilarImages\`, then \`partialMatchingImages\`, then \`fullMatchingImages\`.
- The API's image \`score\` is not surfaced as a confidence percentage because the REST reference marks it deprecated.

Official provider references:
- [Web detection overview and local-image REST request](https://docs.cloud.google.com/vision/docs/detecting-web)
- [WebDetection response fields](https://docs.cloud.google.com/vision/docs/reference/rest/v1/AnnotateImageResponse)

The C11 module in this branch builds the bounded request body and parses the supported response fields. It deliberately does not perform network I/O or manage credentials. The native host must supply an asynchronous HTTPS transport and secure credential access.

## Privacy and security invariants

- The mode is off by default. No image is uploaded until the user explicitly enables the mode and accepts the provider disclosure.
- Kavun sends a prepared derivative, not the original file. The host should resize it to a practical preview resolution, strip EXIF/GPS and other metadata, and keep the request image at or below the C contract's 4 MiB limit.
- The current photo remains local if the provider is unavailable.
- Search results are transient session data by default. Do not persist remote image URLs or thumbnails in the user's album unless a separate save action is added.
- Never place credentials in manifests, logs, source files, localStorage or exported album metadata. Use the OS credential vault.
- Only HTTPS result image URLs are accepted by the C parser. The host thumbnail loader must additionally validate every redirect, reject loopback/private-network destinations, cap download size and decode only supported raster formats.
- Do not send cookies, local filesystem paths, referrer headers or unrelated album metadata to the provider.
- Search is about visual similarity and image provenance. It must not be presented as person identification or face recognition.

## C API added in this branch

Public header: \`include/dak/kavun/photo_search.h\`  
Implementation: \`src/kavun_photo_search.c\`  
Tests: \`tests/test_kavun_photo_search.c\`

The module provides:

- A versioned C ABI and bounded JPEG/PNG input contract.
- A hard 4 MiB prepared-image limit and a maximum of eight returned results.
- An explicit-consent gate before request construction.
- Base64 JSON request construction for the Web Detection endpoint.
- Bounded response parsing with Unicode label decoding, HTTPS URL validation and duplicate elimination.
- Deterministic result ordering with visually similar images first.
- No allocation, disk access, credential access, network access or background polling.

## Remaining integration gates

1. Build Kavun's actual native photo-viewer surface and floating card.
2. Connect a host-owned asynchronous HTTPS adapter with cancellation and strict timeouts.
3. Connect the DAK credential vault for short-lived OAuth tokens.
4. Add a hardened thumbnail loader with redirect and size limits.
5. Add UI tests for consent, rapid photo switching, cancellation, no-results, offline behavior, keyboard navigation and narrow-window layout.

Until those gates pass, the user-facing overlay must be described as specified rather than shipped. The C library is an integration foundation, not proof that the network provider or gallery UI is live.
