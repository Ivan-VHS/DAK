# VANTA — the native DAK OS browser

**Product:** VANTA  
**Canonical application ID:** dak.browser  
**Shell:** Mora  
**Product line:** The web. Yours.

VANTA consolidates the DAK browser concepts into one native application. It keeps the existing Qt WebEngine navigation surface and adds DAK-owned privacy policy, isolated identity containers, local-first search, a light glass interface, and explicit session controls. It is not a Firefox build, a DuckDuckGo wrapper, or a second browser inside Mora.

## Product doctrine

- **Sovereign shell, replaceable renderer:** the native app owns tabs, navigation, identity profiles, permission prompts, local data, policy and UX. Qt WebEngine supplies the current standards-compatible rendering runtime; the application does not embed Firefox or Gecko.
- **Search without a search-company dependency:** DAK Search starts with the user's local history and bookmarks. The public-web index/crawler is a separate DAK-owned service contract (dak.search.v1) and is not presented as online until its crawler, index, ranking and service provider are deployed. Search text is not forwarded to a third-party search engine.
- **Privacy at the request boundary:** VANTA sets DNT and Global Privacy Control request signals, blocks a bounded list of known third-party tracker hosts, and upgrades eligible HTTP requests to HTTPS. This is a practical protection layer, not anonymity or a guarantee against every tracker.
- **Identity containers:** Personal, Work and Banking have separate persistent browser profiles. Temporary sessions use in-memory cookies/cache and are not written into the normal profile.
- **User control:** site permissions require an explicit decision; downloads require a chosen destination; Fire Button clears session state only after confirmation.

## Included surfaces

- Multi-tab browsing, pop-ups in managed tabs, back/forward, zoom, find-in-page and full-screen media.
- Separate Personal / Work / Banking / Temporary containers.
- Local bookmarks and history; local search over those records.
- Privacy Center with tracker policy and DNT/GPC status.
- Focus Mode, text-only Reader Mode and Fire Button.
- User-confirmed downloads and media permissions.
- Existing Tube viewing capability remains a normal web-content workspace; it does not provide a search backend for VANTA.

## Honest maturity boundary

The native desktop browser target is implemented in desktop-native/src/dak_browser.cpp. The pure C request-policy core and its regression tests live in native/browser/. The product contract and design tokens are in this folder.

The following are **not claimed as complete**: a production public-web crawler/index/ranker, an extension compatibility runtime, multi-device encrypted sync, kernel-enforced per-site process isolation, complete anti-fingerprinting, RTC/kernel network sealing, or release certification. The current rendering engine is Qt WebEngine's Chromium-based runtime. Its engine is a replaceable platform dependency, not a Firefox connection.

## Build

From the repository root:

~~~sh
cmake -S desktop-native -B build/desktop-native -DCMAKE_BUILD_TYPE=Release
cmake --build build/desktop-native --target dak-browser dak-vanta-request-policy-tests --parallel
ctest --test-dir build/desktop-native --output-on-failure -R vanta
~~~

Install Qt 6 WebEngine development packages to build the browser UI target. The policy tests themselves are plain C11 and do not need a GUI or network access.
