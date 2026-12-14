# SAM integration

**Source:** https://github.com/Ivan-VHS/SAM  
**Operator surface:** Gatehouse  
**Current implementation:** `cmd/mq-orchestrator` — local Go policy prototype.

SAM owns merge policy evaluation, queue planning, provider adapters and decision receipts. It may request host auto-merge after policy checks; it must never issue an immediate merge or change branch protections. DAK/Mora must not present a prototype as a production merge controller.

**Launch status in Mora:** repository link only. No autonomous merge action is exposed by this catalogue entry.
