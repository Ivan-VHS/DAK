# Glassinecracks — 32 browser concept references

**Purpose:** record product and interaction patterns observed across contemporary browsers. This is a design-reference inventory, not a claim that Glassinecracks has implemented all 32 capabilities. We borrow general interaction principles and write our own native code and visual language.

## Navigation and workspace patterns

1. **Vertical tab rail** — use a side rail to keep full page titles visible when many tabs are open. References: Firefox, Zen, Vivaldi and Chrome.
2. **Named tab groups** — collapse related pages under a short label instead of leaving a flat strip. References: Firefox, Chrome and Edge.
3. **Workspaces** — keep work, personal and research contexts switchable without mixing their open pages. References: Zen, Vivaldi and Floorp.
4. **Tab Islands** — keep pages opened from the same task visually related. Reference: Opera One.
5. **Split View** — compare pages side-by-side rather than constantly switching tabs. References: Dia, Zen, Floorp and Vivaldi.
6. **Glance preview** — open a temporary peek at a link without permanently expanding the tab list. Reference: Zen.
7. **Pinned essentials** — make a small set of important destinations available across navigation contexts. References: Arc and Zen.
8. **Compact chrome** — reclaim page space by hiding secondary controls until they are needed. Reference: Zen.
9. **Quick Command surface** — search open tabs, bookmarks, history and browser commands from one keyboard-first entry point. References: Vivaldi and Zen.
10. **Contextual sidebar** — keep bookmarks, history and tools next to the page instead of covering the page with modal windows. Reference: Firefox.
11. **Web panels** — pin a small number of useful sites beside the current page. References: Vivaldi and Floorp.
12. **Task-specific identity spaces** — separate login and site state for distinct activities. References: Firefox Containers and Floorp.

## Productivity and content patterns

13. **Independent user profiles** — separate settings, sign-ins and personal browsing contexts. References: Chrome, Edge and Vivaldi.
14. **Named session restore** — save a set of tabs and reopen it later as a deliberate project session. Reference: Vivaldi.
15. **Tab hibernation** — unload inactive pages to control resource use while retaining the tab. Reference: Vivaldi.
16. **Tab stacks** — arrange related tabs hierarchically instead of relying only on colour labels. Reference: Vivaldi.
17. **Speed Dial start page** — make favourite destinations visible as a curated launch surface. References: Opera and Vivaldi.
18. **Reader Mode** — present long-form text with reduced clutter and a readable measure. References: Firefox, Chrome and Safari.
19. **Integrated PDF workflow** — treat PDF viewing, forms, annotations and signing as browser-level tasks. References: Firefox and Edge.
20. **On-device translation** — make page translation a native browser action while minimizing the need to upload page content. References: Firefox and Vivaldi.
21. **Page capture** — take a full-page or selected-region snapshot directly from browser chrome. Reference: Vivaldi.
22. **Contextual notes** — keep notes alongside the page or workspace they refer to. Reference: Vivaldi.
23. **Feed reader** — follow chosen RSS/Atom sources without an engagement-optimizing timeline. Reference: Vivaldi.
24. **Download manager** — make progress, destination and completed files visible as one coherent task. References: Firefox, Chrome and Edge.
25. **Keyboard and gesture commands** — let experienced users operate the browser without repeatedly reaching for menus. Reference: Vivaldi.

## Privacy and trust patterns

26. **Pre-load tracker blocking** — stop known third-party trackers before their resources execute. References: DuckDuckGo and Brave.
27. **Cookie partitioning** — isolate cross-site cookie state instead of relying only on a list of known tracker domains. Reference: Firefox Total Cookie Protection.
28. **Fingerprinting resistance** — reduce the distinguishability of browser/device characteristics. References: Mullvad Browser, Tor Browser and Brave.
29. **One-action data clearing** — clear recent local browsing data through an explicit user-confirmed action. Reference: DuckDuckGo Fire Button.
30. **Global Privacy Control** — send the standardized opt-out signal to sites that recognize it. References: DuckDuckGo and Brave.
31. **Cookie-consent assistance** — choose privacy-preserving consent options when a reliable site-specific implementation exists. Reference: DuckDuckGo.
32. **Optional page-aware AI / split workspace** — let users place a page, notes and an assistant beside each other, only when explicitly enabled and under clear data controls. References: Dia and DuckDuckGo's optional AI experience.

## Source index

- Firefox features and sidebar: https://www.firefox.com/en-US/features/all/ and https://www.firefox.com/en-US/features/sidebar-browser/
- Firefox Total Cookie Protection: https://www.firefox.com/en-US/features/total-cookie-protection/
- DuckDuckGo privacy protections: https://duckduckgo.com/duckduckgo-help-pages/privacy/web-tracking-protections
- DuckDuckGo protection overview: https://duckduckgo.com/duckduckgo-help-pages/company/how-does-duckduckgo-protect-privacy
- Brave Shields: https://brave.com/shields/
- Vivaldi feature index: https://vivaldi.com/features/
- Vivaldi Workspaces: https://vivaldi.com/features/workspaces/
- Opera Tab Islands: https://blogs.opera.com/news/2023/06/opera-tab-islands/
- Zen Browser feature overview: https://zen-browser.app/welcome/
- Floorp feature overview: https://floorp.app/en
- Orion Browser feature overview: https://orionbrowser.com/
- Dia browser split-view reporting: https://www.theverge.com/tech/1056331/dia-browser-splits-ai
- Chrome vertical tabs and reading mode: https://blog.google/products-and-platforms/products/chrome/new-chrome-productivity-features/
- Privacy Guides desktop browser guidance: https://www.privacyguides.org/en/desktop-browsers/

## Adoption rule

A pattern moves from reference to implementation only when it has a concrete user outcome, a DAK-owned API or module boundary, a privacy and failure-state design, keyboard/accessibility behavior, and executable acceptance tests. The browser must not mark a planned feature as active or show a decorative control that has no working behavior.
