# DAK Mobile OS — feature contracts

This document turns the 13 requirements from the product discussion into bounded system contracts. Each native policy entry point is implemented in `native/src/mobile_policy.c`; hardware/framework effects are separate integration work.

## 1. Context-aware quiet mode

**Policy:** enter quiet mode only when at least two independent evidence classes agree: environment (Bluetooth beacon or Wi-Fi profile), schedule (calendar or bedtime schedule), and stationary motion. The engine uses monotonic time and 180–300 second enter/exit hysteresis. A location fix alone is never sufficient.

**Integration:** local rule store, sensor/motion provider, Bluetooth/Wi-Fi profile provider and calendar adapter. The platform host applies vibrate/silent mode only through the user's selected policy and supported DND contract.

## 2. Outbox undo buffer

**Policy:** a queued item has a 5–10 second cancellation window. It moves through QUEUED → READY → IN_FLIGHT → SENT. Cancellation is allowed only before the transport claim; an IN_FLIGHT or SENT item cannot be represented as undone.

**Integration:** durable transactional outbox and explicit DAK messaging/mail adapter. Applications that do not expose an integration point cannot be given a guaranteed system-wide undo promise. The transport must persist idempotency keys and recover pending state after process death.

## 3. Battery, thermal and network budget

**Policy:** distinguish critical notifications, synchronization and indexing. Grants never exceed the remaining time/byte budget. Sync is deferred on low battery, serious thermal state, metered network or data-saver. Indexing is deferred at a higher battery threshold and moderate thermal state.

**Integration:** one DAK scheduler policy over battery, thermal and network-stat providers. The C core computes grants; privileged host adapters enforce them. Never claim that a policy hint directly changes CPU frequency.

## 4. Ghost Collections

**Policy:** store stable `file_id → collection_id` links, not copied files. Removing a link never deletes the original. An original-deleted event marks the link as missing. The native core caps a collection link batch at 1024 entries.

**Integration:** MediaStore/Storage Access Framework or DAK VFS identifiers, durable database, stale-reference repair and permission-aware URI access.

## 5. One-hand mode

**Policy:** activate only when the host's grip detector reports a valid left/right side and confidence of at least 750/1000. The default touch target scaling hint is 1250/1000. The native core does not infer grip from raw sensors.

**Integration:** touch telemetry provider, safe-area/inset handling, Mora Mobile and SystemUI layout transforms, manual override and accessibility conflict handling.

## 6. Privacy audit

**Policy:** aggregate per-app/per-day counts for clipboard reads, foreground/background location, camera, microphone, screen wake and sensor access. Counter rollover is explicit. No sensitive payload is stored.

**Integration:** instrument protected system-service entry points such as permission/AppOps and audited access brokers. A listener or ordinary application cannot reliably observe every privileged access; complete coverage requires platform integration.

## 7. Focus Capsule

**Policy:** while focus is active, allow explicit allow-list entries and a repeated call from the same opaque caller token within 180 seconds. Other calls go to a digest/notification summary. Invalid or decreasing monotonic timestamps are rejected.

**Integration:** Telecom and NotificationManager adapters, privacy-preserving caller tokenization, emergency-call policy and accessible session controls.

## 8. Local Vision

**Policy:** only admit a request when a verified model is ready, local-only execution is selected, and the document is within the configured limit (default upper bound 16 MiB). Admission is not proof that OCR or translation inference succeeded.

**Integration:** offline OCR/translation models, quantized CPU/NPU runtime, Ukrainian language assets, text-selection provider, PDF/image permission grants and memory budgets.

## 9. Adaptive Color Engine

**Policy:** derive bounded warmth, white/black luminance and contrast-trim hints from ambient lux, time of day and user strength. Out-of-range time/strength is rejected.

**Integration:** display compositor or platform color transform. The policy output is a hint, not a claim of clinical eye protection or spectral safety.

## 10. Sandbox

**Policy:** fail closed when isolation is not confirmed. Granted capabilities are the intersection of requested capabilities, DAK policy and explicit user approval. Unknown capability bits are rejected.

**Integration:** isolated UID/profile, SELinux domain, seccomp, namespace/cgroup policy, private data directory, storage broker and network policy. A UI container without kernel isolation is not an acceptable sandbox.

## 11. App hibernation

**Policy:** eligible after 14 days without foreground use only if state was saved and the app is not exempt, in a call, or holding critical work. A real hibernation manager must cancel/defer alarms and jobs consistently and restore state safely.

**Integration:** Package/Process/Alarm/Job managers, app standby policy, backup/state checkpoint contract and explicit user exceptions.

## 12. Subscription Ledger

**Policy:** only user-confirmed records generate reminders. The reminder becomes due within 48 hours before the stored due time. Recognition from a notification alone is only a candidate, not confirmed financial truth.

**Integration:** local encrypted ledger, explicit receipt/notification import, user review, timezone-aware billing dates and local notification scheduling.

## 13. Simplicity Mode

**Policy:** manual, scheduled or user-confirmed comfort triggers enable a reduced profile with 4–6 visible primary apps, hidden badges and larger text. Three-or-fewer selected apps are rejected until the user selects a valid primary set.

**Integration:** Mora Mobile launcher, accessibility font scale, notification badge API and reversible profile store. Emergency and critical system surfaces remain available.

## Common acceptance rules

- All input structs are validated before state mutation.
- Time calculations use monotonic time for transient windows and UTC epoch time for calendar/billing records.
- All counters, collections, queues and document sizes are bounded.
- The C core does not access user data, devices, network or platform APIs.
- A feature is marked platform-integrated only after adapter tests and target-device evidence exist.
