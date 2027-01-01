# VANTA / DAK Search — Sovereign Search Architecture v1

**Canonical client:** dak.browser (VANTA)  
**Service contract:** dak.search.v1  
**Status:** architecture + local index slice; public-web service provider not deployed.

## 1. Non-negotiable boundary

VANTA must not proxy queries through DuckDuckGo, Google, Bing, a metasearch API, or an embedded search widget. The public-web search product is a DAK-owned service with its own crawler, index, ranker, policy engine and API. The client never disguises an external provider as DAK Search.

Until the DAK public index is available, the address bar searches local bookmarks and browsing history only. It must say so plainly. No query text is sent to an outside provider.

## 2. Service topology

~~~text
VANTA address bar
   |-- local index (history + bookmarks; immediate, offline)
   |
   +-- dak.search.v1 (future authenticated OS service)
          |-- query parser / locale normalizer
          |-- DAK crawler scheduler
          |-- robots and publisher policy gate
          |-- fetch / MIME / size / redirect safety
          |-- canonical URL and duplicate resolver
          |-- document parser and metadata extractor
          |-- inverted index + freshness ledger
          |-- lexical ranker + quality / spam filters
          |-- safe result serializer
~~~

The service boundary is an OS capability, not a browser-side hard-coded endpoint. The network service, storage provider and crawler have separate trust identities and resource budgets.

## 3. Crawl and indexing policy

- Respect robots exclusion, publisher rate limits, Retry-After, crawl-delay where available, and explicit deny lists.
- Fetch only public HTTP(S) content; reject private, loopback, link-local and reserved address ranges after DNS resolution and on every redirect to prevent SSRF.
- Cap redirects, response bytes, decompression expansion, MIME types, per-host concurrency and total crawl budget.
- Do not execute page JavaScript during indexing.
- Store canonical URL, title, headings, language, publication/update hints, text segments, crawl timestamp, response digest and policy decision.
- Keep source content separate from extracted metadata. Support deletion/re-crawl and publisher opt-out.
- Never index browser passwords, cookies, private-container pages, local files or private-session URLs.

## 4. Ranking

The initial ranker should combine BM25-style lexical relevance, title/heading boosts, language match, freshness decay, host diversity and abuse penalties. Personalization is opt-in and stays on-device. No user profile or query history is sold or exported for ad targeting. A result must be explainable by recorded ranking features.

## 5. Search response contract

A result item contains:
- stable document ID;
- canonical HTTP(S) URL;
- title and short text excerpt;
- host and language;
- crawl time and source digest;
- ranking explanation fields;
- safe-preview / content-type indicators.

Results must not contain active HTML. Navigation is a separate user gesture and passes through VANTA's network policy.

## 6. Delivery gates

1. Service contract and schema versioning.
2. Local-first history/bookmark search (client slice).
3. Crawler with SSRF/robots/rate controls and test corpus.
4. Index storage, canonicalization, deduplication and deletion.
5. Ranker offline evaluation against a judged corpus.
6. dak.search.v1 provider, auth and permission tests.
7. VANTA remote-search UI only after the service passes the gates.

This specification is not evidence that an internet-wide index or crawler currently exists.
