from __future__ import annotations

import unittest

from scripts.compare_benchmarks import SCHEMA, compare_suites


def suite(values, *, warmup=()):
    runs = [{"integer_ms": value} for value in values]
    runs.extend({"integer_ms": value, "warmup": True} for value in warmup)
    return {"schema": SCHEMA, "repeat": len(runs), "runs": runs}


class BenchmarkDistributionTests(unittest.TestCase):
    def test_non_warmup_distribution_exposes_tail_and_spread(self):
        report = compare_suites(
            suite([10, 10, 10, 10, 10], warmup=[999]),
            suite([10, 20, 20, 20, 20], warmup=[1]),
        )
        metric = report["metrics"]["integer_ms"]
        self.assertEqual(metric["baseline_samples"], 5)
        self.assertEqual(metric["candidate_samples"], 5)
        self.assertEqual(metric["baseline_distribution"]["p95"], 10.0)
        self.assertEqual(metric["candidate_distribution"]["p95"], 20.0)
        self.assertEqual(metric["candidate_distribution"]["p99"], 20.0)
        self.assertEqual(metric["candidate_distribution"]["max"], 20.0)
        self.assertEqual(metric["candidate_distribution"]["p50"], 20.0)

    def test_tail_metrics_do_not_replace_median_regression_rule(self):
        baseline = suite([10, 10, 10, 10, 10])
        candidate = suite([10, 10, 10, 10, 100])
        metric = compare_suites(baseline, candidate)["metrics"]["integer_ms"]
        self.assertEqual(metric["candidate_median"], 10.0)
        self.assertEqual(metric["status"], "within_threshold")
        self.assertEqual(metric["candidate_distribution"]["p95"], 100.0)

    def test_distribution_summary_is_deterministic_for_even_sample_count(self):
        metric = compare_suites(suite([1, 2, 3, 4]), suite([1, 2, 3, 4]))["metrics"]["integer_ms"]
        self.assertEqual(metric["baseline_distribution"]["p50"], 2.5)
        self.assertEqual(metric["baseline_distribution"]["min"], 1.0)
        self.assertEqual(metric["baseline_distribution"]["max"], 4.0)
        self.assertEqual(metric["baseline_distribution"]["median_absolute_deviation"], 1.0)


if __name__ == "__main__":
    unittest.main()
