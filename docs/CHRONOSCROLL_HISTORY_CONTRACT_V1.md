# ChronoScroll message history contract v1

**Owner:** DAK / Duck OS  
**Language:** Reaper `.rpr`  
**Status:** executable policy and merge contract; no database adapter, network fetcher or native chat UI is claimed.

## Scope and ownership

`duckos/storage/chrono_scroll.rpr` owns deterministic policy for earlier-message requests, cursor validation, page validation, chronological merging, deduplication, retry limits and visible loading-state text.

It is deliberately separate from `duckos/storage/history.rpr`, which models branchable local revision history. A message timeline is not a revision graph.

## Ordering and keyset cursor

A message record is `[message_id, created_at_ms, body_text]`. The stable keyset is:

```text
ORDER BY created_at_ms DESC, message_id DESC
```

The cursor is `[created_at_ms, message_id]`. A record belongs to an earlier page only when:

```text
created_at_ms < cursor.created_at_ms
OR (
  created_at_ms == cursor.created_at_ms
  AND message_id < cursor.message_id
)
```

The tuple comparison makes equal timestamps deterministic. The storage adapter fetches in descending order for keyset pagination, then reverses the bounded page before passing it to the UI contract. The UI buffer is therefore strictly chronological ASC.

## Load and merge rules

| Policy | Value |
|---|---:|
| Page size | 40 messages |
| Prefetch threshold | 10 remaining messages |
| Concurrent earlier fetches | 1 |
| Maximum context window | 200 messages |
| Gap stitching limit | 200 items |
| Retry attempts | 3 |
| Backoff | 150 ms, 300 ms, 600 ms; capped at 2,000 ms |

The module validates the requested cursor and page size, triggers prefetch only at or below the ten-message threshold, refuses a second concurrent request, validates strict page order and rejects duplicate IDs inside a page. The merge performs an ordered merge of the earlier page and the existing buffer. Repeated IDs with identical contents are collapsed; an ID whose timestamp or payload differs is treated as a conflict.

A gap report of up to 200 items can be stitched by the storage adapter. A larger gap must halt pagination and request a resynchronization. The Reaper module only classifies the reported gap; it does not pretend to detect holes in a database that has not been connected.

The loading label is emitted only while a request is actually in flight. An empty valid page returns the beginning-of-history marker.

## Executable verification

The root `contract_tests.rpr` exercises:
- keyset boundaries and equal-timestamp tie-breaking;
- ASC UI-page validation and page-size limits;
- ordered overlap merge and ID deduplication;
- conflicting duplicate IDs;
- concurrent-load exclusion and loading label;
- end-of-history, gap and retry boundaries.

The repository contract workflow executes `contract_tests.rpr` in both Reaper Tree-walk and VM engines. This verifies the policy module, not an unimplemented persistence layer or chat UI.
