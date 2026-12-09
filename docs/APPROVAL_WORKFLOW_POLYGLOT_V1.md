# DAK Approval Workflow v1 — Reaper + C11 + C++17 + .NET 8

**Scope:** DAK user-space approval policy and shared monetary arithmetic.  
**Status:** implementation source and local native adapter checks added; repository CI is the integration gate.  
**Not a kernel feature:** no privileged code, device operation, payment rail or kernel ABI is introduced.

## 1. Language ownership

One approval policy implementation is maintained in Reaper. The other languages adapt the same monetary contract instead of implementing independent policy engines:

| Layer | Language | Responsibility | Boundary |
|---|---|---|---|
| Workflow policy | Reaper | Rule selection, stages, quorum, budgets, request states, delegation decisions, SLA decisions and audit events | Reference runtime / VM, user-space only |
| Money ABI | C11 | Integer minor-unit validation, scale conversion, currency-safe comparison/addition, checked rational rounding | Shared host library; no kernel dependency |
| Native consumer | C++17 | Immutable RAII-style \`Money\` value wrapper | Calls the C11 ABI; contains no separate arithmetic |
| Managed consumer | C# / .NET 8 | \`MoneyAmount\` and P/Invoke wrapper | Calls the same C11 ABI; no duplicate workflow policy |
| Contract | JSON Schema Draft 2020-12 + JSON vectors | Versioned external request/rule contract and conformance cases | Host serialization boundary |

The C++ and C# adapters are intentionally scoped to money values. Approval decisions remain Reaper-owned. The repository does not claim that the complete Reaper workflow engine has been ported to .NET or C++.

## 2. Monetary representation

The canonical value is:

\`[amount_minor: int64, scale: int32, currency: ISO-style uppercase 3-letter code]\`

Examples:

- \`[123456, 2, "USD"]\` represents 1234.56 USD.
- \`[123456, 3, "KWD"]\` represents 123.456 KWD.

Binary floating-point (\`float\` / \`double\`) is not used for amount values, comparison or threshold evaluation. The shared ABI currently accepts scale 0 through 12 and checks currency identity before adding or comparing values.

Scale reduction uses round-half-to-even. The rational adjustment operation accepts a non-negative integer numerator and positive integer denominator, computes an exact integer result using portable C11 arithmetic, and returns OVERFLOW when the rounded result cannot fit \`int64\`. This is arithmetic only: it does not retrieve FX rates, tax rates or their provenance.

### C ABI

Header: \`include/dak/approval/money.h\`  
Implementation: \`native/approval/money.c\`

Exported operations:

- \`dak_approval_money_validate\`
- \`dak_approval_money_rescale\`
- \`dak_approval_money_compare\`
- \`dak_approval_money_add\`
- \`dak_approval_money_apply_ratio\`
- \`dak_approval_abi_version\`

The ABI is version 1. Stable status codes distinguish invalid arguments, currency mismatch, unsupported scale and overflow.

### C++ and .NET

C++ source lives in \`bindings/cpp/\` and links to \`dak_approval_money\`. The wrapper owns a string currency value and converts native status codes to \`MoneyError\`.

The .NET 8 adapter lives in \`bindings/csharp/Dak.Approval.Interop/\`. It requires \`DAK_APPROVAL_MONEY_LIBRARY\` to point to an absolute path of the trusted shared library. The adapter checks the native ABI version before using the functions. It does not search PATH or load a library by ambient name.

The .NET conformance runner consumes the same \`tests/fixtures/approval-money-v1.json\` vectors as the C11 and C++ test path. The repository CI builds the native library and runs the .NET 8 runner. A local .NET execution is not claimed unless that job succeeds.

## 3. Rule and request contract

External JSON shape is defined by \`schemas/approval-workflow.v1.schema.json\`. Canonical rule fixture: \`tests/fixtures/approval-workflow-v1.json\`.

A rule contains:

- \`rule_id\`, \`version\`, \`priority\`;
- currency and scale;
- inclusive minimum and maximum minor-unit thresholds;
- optional department, category and risk filters;
- ordered approval stages.

Rules are selected by exact currency/context and inclusive amount range. Highest priority wins; version breaks a priority tie. Unbounded maximum is represented as JSON \`null\` and maps to \`INT64_MAX\` in the current Reaper value tuple.

Stage modes are \`ALL\`, \`ANY\` and \`QUORUM\`. SLA behavior is explicit: \`NONE\` continues waiting, \`REJECT\` terminates the request, and \`ESCALATE\` adds the configured escalation actors to the active stage after the SLA. A quorum is not silently changed when escalation occurs.

### Reaper value mapping

The current Reaper reference module uses bounded positional lists internally. The 22-field request tuple maps in order to:

1. schema, 2. request ID, 3. requester ID, 4. amount minor, 5. scale, 6. currency,
7. department, 8. category, 9. risk, 10. payload hash, 11. approved payload hash,
12. status, 13. created time, 14. expiry time, 15. period budget, 16. decisions,
17. delegations, 18. matched rule ID, 19. matched rule version,
20. active stage index, 21. stage-start time, 22. audit events.

The JSON Schema is the external wire contract; a production JSON serializer/transport adapter is not claimed by this change.

## 4. State machine and decision flow

Request statuses:

- \`DRAFT\` — request may be edited.
- \`PENDING\` — a frozen rule version and payload hash are being evaluated.
- \`APPROVED\` — every configured stage has satisfied its approval condition.
- \`REJECTED\` — a mandatory rejection, configured SLA rejection or budget-overrun decision terminated the request.
- \`CANCELLED\` — requester withdrew an eligible draft/pending request.
- \`EXPIRED\` — request TTL elapsed.

The Reaper contract also returns \`NO_RULE_MATCHED\`, \`RULE_VERSION_UNAVAILABLE\`, \`REQUEST_CHANGES\` and \`DENY\` outcomes as evaluation/command results; these are not extra stored request statuses.

A decision records actor, action, timestamp, comment, payload hash and optional delegate. Delegations are bounded to an actor, request payload and expiry. The caller must supply the result of its own authorization check before a delegation is recorded; DAK does not introduce an identity provider in this change.

## 5. Payload integrity and audit

Submission freezes \`matched_rule_id\` and \`matched_rule_version\`. A pending request keeps the hash it was submitted with. If the caller reports a changed payload hash, the Reaper policy returns the request to \`DRAFT\`, clears prior approvals/delegations and appends a \`PAYLOAD_CHANGED\` event.

The host is responsible for computing SHA-256 over a canonical payload representation. The Reaper reference policy validates the hash's shape and equality; it does not compute or cryptographically verify SHA-256 itself.

The Reaper module returns an ordered audit-event list with sequence, event type, actor, timestamp, amount snapshot, payload hash and frozen rule version. This is an in-memory policy result, not durable tamper-evident audit storage. A production host must persist it transactionally and protect it from mutation.

## 6. Budget and side-effect boundary

A period budget compares the projected amount against a currency/scale-matched cumulative limit. The workflow policy returns state and decisions only.

It does not execute a payment, purchase, release or permission change. Any consuming system must verify \`APPROVED\`, the unchanged payload hash and the frozen rule revision in the same atomic transaction as its side effect, with an idempotency key or equivalent race protection.

## 7. Build and verify

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDAK_BUILD_NATIVE_MORA=OFF
cmake --build build --parallel
ctest --test-dir build --output-on-failure
python tools/validate_approval_money.py --library build/approval/bin/libdak_approval_money.so
python -m unittest tests.test_approval_contracts tests.test_approval_workflow -v
~~~

On Windows the shared library is emitted to \`build/approval/bin/dak_approval_money.dll\`; on Linux it is \`build/approval/bin/libdak_approval_money.so\`.

For .NET 8:

~~~powershell
$env:DAK_APPROVAL_MONEY_LIBRARY = (Resolve-Path "build/approval/bin/dak_approval_money.dll").Path
dotnet run --project bindings/csharp/Dak.Approval.Conformance/Dak.Approval.Conformance.csproj -- tests/fixtures/approval-money-v1.json
~~~

The workflow adds C11, C++17, Python schema/reference tests and .NET 8 shared-vector conformance. The local integration environment did not provide the .NET SDK; the .NET result must therefore be read from CI, not inferred from the source being present.

## 8. Explicitly out of scope

- Durable audit journal, signing, external time authority or event store.
- Identity-provider integration, role resolution and independent delegation authorization.
- Production FX/tax rate sourcing, market data, rate timestamps and multi-currency settlement.
- JSON HTTP/gRPC server or direct C#/C++ workflow-policy endpoint.
- Payment execution, ERP integration, transactional outbox or idempotency service.
- Kernel enforcement, system calls, driver ABI or privileged process.

These are integration stages beyond the current reference-policy and money-interop scope.
