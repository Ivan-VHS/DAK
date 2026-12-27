# Pytyliki TRACE Ledger v1

**Status:** native C11 bounded ledger implemented; automatic collection, file persistence and GUI history are not part of this increment.

## Purpose

TRACE already defines validated measurement records with units, context, source digest, observation window, sample count, uncertainty and quality. The ledger adds a bounded, append-only in-memory history around those records so callers can preserve run order, detect duplicate submissions and compare the latest compatible pair.

## Contract

- Stores only records accepted by `pl_trace_validate`; it does not poll a processor or collect telemetry.
- Uses caller-owned storage and supports at most 1024 entries.
- Assigns monotonically increasing sequence numbers beginning at 1.
- Does not overwrite records when full.
- An identical source/metric/unit/context/window/quality identity with identical measurement values is a duplicate; the same identity with conflicting values is rejected as a conflict.
- `pl_trace_ledger_compare_latest` delegates compatibility and uncertainty-envelope logic to `pl_trace_compare`. Unknown or disputed evidence remains non-comparable according to TRACE semantics.
- No file I/O, network transfer, hardware reconfiguration or personal/device identifier storage is introduced.

## API

`pl_trace_ledger_init`, `pl_trace_ledger_append`, `pl_trace_ledger_read` and `pl_trace_ledger_compare_latest` are declared in `src/trace_ledger.h`. The source is compiled into `pytyliki_measurement_objects` and therefore the existing `pytyliki_core` compatibility aggregate.

## Current boundary

The in-memory ledger is implemented and unit-tested. No benchmark CLI, Win32 panel or persistence provider is wired to it yet. Callers decide which already-validated measurements to append and own the storage lifetime. Measurement comparison is contextual evidence, not a universal hardware ranking or certification.

## Verification

`trace-ledger-v1` covers append order, duplicate and conflict rejection, latest-pair comparison, indexed reads, missing records and invalid source digests.
