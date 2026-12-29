import unittest

from kaskad_k3.frameworks import (
    Binding, Frame, FrameworkCompositionError, Port, Work, compose_framework,
)


class FrameworkCompositionTests(unittest.TestCase):
    def setUp(self):
        self.frames = (
            Frame("source-frame", (Port("result", "numeric.vector", "output"),)),
            Frame("consumer-frame", (
                Port("input", "numeric.vector", "input"),
                Port("report", "text.report", "output"),
            )),
        )
        self.work = (
            Work("source", "source-frame", estimated_ms=10, memory_bytes=1024),
            Work("consumer", "consumer-frame", dependencies=("source",),
                 estimated_ms=20, memory_bytes=2048),
        )

    def test_composes_typed_graph_with_bounded_resources(self):
        plan = compose_framework(
            self.frames, self.work,
            (Binding("source", "result", "consumer", "input"),),
            max_estimated_ms=40, max_memory_bytes=4096,
        )
        self.assertEqual(plan.ordered_work, ("source", "consumer"))
        self.assertEqual(plan.total_estimated_ms, 30)
        self.assertEqual(plan.total_memory_bytes, 3072)

    def test_rejects_incompatible_ports(self):
        frames = (
            Frame("a", (Port("out", "text", "output"),)),
            Frame("b", (Port("in", "number", "input"),)),
        )
        with self.assertRaisesRegex(FrameworkCompositionError, "incompatible"):
            compose_framework(
                frames,
                (Work("a", "a"), Work("b", "b")),
                (Binding("a", "out", "b", "in"),),
            )

    def test_rejects_cycles_and_over_budget_plans(self):
        cycle = (
            Work("a", "source-frame", dependencies=("b",)),
            Work("b", "consumer-frame", dependencies=("a",)),
        )
        with self.assertRaisesRegex(FrameworkCompositionError, "cycle"):
            compose_framework(self.frames, cycle)
        with self.assertRaisesRegex(FrameworkCompositionError, "time"):
            compose_framework(self.frames, self.work, max_estimated_ms=1)


if __name__ == "__main__":
    unittest.main()
