from __future__ import annotations

import unittest

from dak.ecosystem.connection_fg import (
    Component,
    Connection,
    ConnectionFGError,
    PortContract,
    SCHEMA,
    validate_graph,
)


def component(
    component_id: str,
    *,
    output: bool = False,
    capabilities: tuple[str, ...] = (),
    version: str = "1.2.0",
    payload: int = 4096,
) -> Component:
    ports = []
    if output:
        ports.append(PortContract(
            id="out",
            direction="out",
            data_type="audio.sample-block",
            version=version,
            max_payload_bytes=payload,
            required_capabilities=("audio.read",) if "audio.read" in capabilities else (),
        ))
    else:
        ports.append(PortContract(
            id="in",
            direction="in",
            data_type="audio.sample-block",
            version=version,
            max_payload_bytes=payload,
        ))
    return Component(component_id, tuple(ports), capabilities)


class ConnectionFGTests(unittest.TestCase):
    def test_valid_graph_returns_stable_topological_plan(self) -> None:
        nodes = (
            component("renderer", output=True, capabilities=("audio.read",)),
            component("mixer"),
            component("printer"),
        )
        edges = (
            Connection("renderer", "out", "mixer", "in"),
            Connection("mixer", "out", "printer", "in"),
        )
        plan = validate_graph(nodes, edges)
        self.assertEqual(plan.schema, SCHEMA)
        self.assertEqual(plan.topological_order, ("renderer", "mixer", "printer"))
        self.assertEqual(len(plan.connections), 2)
        self.assertEqual(plan.connections[0].effective_max_payload_bytes, 4096)

    def test_graph_order_is_input_order_independent(self) -> None:
        a = component("a", output=True)
        b = component("b")
        c = component("c")
        edge = Connection("a", "out", "b", "in")
        first = validate_graph((a, b, c), (edge,))
        second = validate_graph((c, b, a), (edge,))
        self.assertEqual(first, second)

    def test_payload_bound_is_clamped_to_explicit_edge_limit(self) -> None:
        plan = validate_graph(
            (component("source", output=True, payload=2048), component("sink", payload=1024)),
            (Connection("source", "out", "sink", "in", max_payload_bytes=512),),
        )
        self.assertEqual(plan.connections[0].effective_max_payload_bytes, 512)

    def test_unknown_endpoint_and_duplicate_edges_are_rejected(self) -> None:
        source = component("source", output=True)
        sink = component("sink")
        with self.assertRaises(ConnectionFGError):
            validate_graph((source,), (Connection("source", "out", "missing", "in"),))
        edge = Connection("source", "out", "sink", "in")
        with self.assertRaises(ConnectionFGError):
            validate_graph((source, sink), (edge, edge))

    def test_wrong_direction_is_rejected(self) -> None:
        with self.assertRaises(ConnectionFGError):
            validate_graph(
                (component("left"), component("right")),
                (Connection("left", "in", "right", "in"),),
            )

    def test_incompatible_type_or_major_version_is_rejected(self) -> None:
        source = component("source", output=True)
        wrong_type = Component("sink", (
            PortContract("in", "in", "video.frame", "1.0.0", 4096),
        ))
        with self.assertRaises(ConnectionFGError):
            validate_graph((source, wrong_type), (Connection("source", "out", "sink", "in"),))
        wrong_version = component("sink", version="2.0.0")
        with self.assertRaises(ConnectionFGError):
            validate_graph((source, wrong_version), (Connection("source", "out", "sink", "in"),))

    def test_missing_capability_is_rejected(self) -> None:
        source = Component("source", (
            PortContract("out", "out", "event.v1", "1.0.0", 256, ("network.send",)),
        ))
        sink = Component("sink", (
            PortContract("in", "in", "event.v1", "1.0.0", 256),
        ))
        with self.assertRaisesRegex(ConnectionFGError, "lacks required port capability"):
            validate_graph((source, sink), (Connection("source", "out", "sink", "in"),))

    def test_cycles_and_oversized_edge_limits_are_rejected(self) -> None:
        a = component("a", output=True)
        b = component("b", output=True)
        with self.assertRaisesRegex(ConnectionFGError, "cycle"):
            validate_graph(
                (a, b),
                (Connection("a", "out", "b", "in"), Connection("b", "out", "a", "in")),
            )
        with self.assertRaisesRegex(ConnectionFGError, "exceeds an endpoint"):
            validate_graph(
                (a, component("sink")),
                (Connection("a", "out", "sink", "in", max_payload_bytes=8192),),
            )

    def test_invalid_semver_and_duplicate_component_are_rejected(self) -> None:
        bad = Component("bad", (PortContract("out", "out", "x", "v1", 10),))
        with self.assertRaisesRegex(ConnectionFGError, "strict major"):
            validate_graph((bad,), ())
        with self.assertRaisesRegex(ConnectionFGError, "duplicate component"):
            validate_graph((component("same"), component("same")), ())


if __name__ == "__main__":
    unittest.main()
