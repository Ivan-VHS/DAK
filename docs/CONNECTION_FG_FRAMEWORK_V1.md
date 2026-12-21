# Connection FG Framework v1

**Repository:** DAK  
**Module:** `dak.ecosystem.connection_fg`  
**Status:** initial pure-Python validation and planning implementation

## Purpose

Connection FG (Connection Framework Graph) is a typed connection planner for DAK user-space components and ecosystem adapters. It verifies that two declared ports can be connected before a host service attempts any work.

It complements `federation/integration-graph.v1.json`: that file records the portfolio's repositories and known cross-project interfaces; Connection FG validates the finer-grained component, port, version, capability and payload contracts inside a proposed graph.

## Contract

A component publishes:
- a stable component identifier;
- input/output ports;
- a semantic data type and strict `major.minor.patch` contract version;
- a maximum payload size;
- capabilities required by each port.

A connection must link an output to an input, use the same data type, share the same major contract version and obey both endpoint payload limits. A component may not satisfy a required port capability merely because a different component has it.

## API

`validate_graph(components, connections) -> GraphPlan`

The returned plan contains a deterministic topological component order and normalized connections with effective payload limits. Input ordering does not affect the plan.

Validation rejects duplicate identifiers, unknown ports, wrong directions, type/version mismatches, missing capabilities, self-links, duplicate links, oversized payload limits and dependency cycles.

## Safety and scope

Connection FG is a pure planning library. It does not open sockets, load shared libraries, launch services, run peer code, mint capabilities, alter DAK kernel state or execute a planned graph. The host runtime must independently authenticate principals, enforce the DAK capability ledger and record actual execution receipts.

The framework uses explicit local contracts; it does not infer trust from a repository name or a matching schema string. It is not a service mesh or a replacement for DAK IPC.

## Verification

```sh
python -m unittest discover -s tests -p test_connection_fg.py -v
```
