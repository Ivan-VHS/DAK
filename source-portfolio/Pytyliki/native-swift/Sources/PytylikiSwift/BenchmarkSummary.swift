import Foundation
import PytylikiCore

public enum BenchmarkSummaryError: Error, Equatable {
    case emptySampleSet
    case invalidSampleCount
    case nonFiniteSample(Int)
    case negativeSample(Int)
    case nonFiniteMetric(String)
    case negativeMetric(String)
    case inconsistentRange
    case inconsistentPercentiles
    case meanOutsideRange
    case cAnalysisFailed
}

/// A safe Swift projection of the statistics emitted by the C11 benchmark core.
/// This model validates evidence; it never starts a benchmark or probes hardware.
public struct BenchmarkSummary: Codable, Equatable, Sendable {
    public let sampleCount: Int
    public let minimum: Double
    public let maximum: Double
    public let mean: Double
    public let median: Double
    public let p90: Double
    public let p95: Double
    public let p99: Double
    public let sampleStandardDeviation: Double
    public let coefficientOfVariation: Double
    public let medianAbsoluteDeviation: Double

    enum CodingKeys: String, CodingKey {
        case sampleCount = "sample_count"
        case minimum, maximum, mean, median, p90, p95, p99
        case sampleStandardDeviation = "sample_standard_deviation"
        case coefficientOfVariation = "coefficient_of_variation"
        case medianAbsoluteDeviation = "median_absolute_deviation"
    }

    public func validate() throws {
        guard sampleCount > 0, sampleCount <= 100_000 else {
            throw BenchmarkSummaryError.invalidSampleCount
        }

        let metrics: [(String, Double)] = [
            ("minimum", minimum), ("maximum", maximum), ("mean", mean),
            ("median", median), ("p90", p90), ("p95", p95), ("p99", p99),
            ("sample_standard_deviation", sampleStandardDeviation),
            ("coefficient_of_variation", coefficientOfVariation),
            ("median_absolute_deviation", medianAbsoluteDeviation)
        ]
        for (name, value) in metrics where !value.isFinite {
            throw BenchmarkSummaryError.nonFiniteMetric(name)
        }
        for (name, value) in metrics where value < 0 {
            throw BenchmarkSummaryError.negativeMetric(name)
        }

        guard minimum <= median, median <= maximum, minimum <= maximum else {
            throw BenchmarkSummaryError.inconsistentRange
        }
        guard median <= p90, p90 <= p95, p95 <= p99, p99 <= maximum else {
            throw BenchmarkSummaryError.inconsistentPercentiles
        }
        guard mean >= minimum, mean <= maximum else {
            throw BenchmarkSummaryError.meanOutsideRange
        }
    }

    /// Uses the exact C11 benchmark core for analysis, then validates the returned evidence.
    public static func analyze(samples: [Double]) throws -> Self {
        guard !samples.isEmpty else { throw BenchmarkSummaryError.emptySampleSet }
        guard samples.count <= 100_000 else { throw BenchmarkSummaryError.invalidSampleCount }
        for (index, sample) in samples.enumerated() {
            guard sample.isFinite else { throw BenchmarkSummaryError.nonFiniteSample(index) }
            guard sample >= 0 else { throw BenchmarkSummaryError.negativeSample(index) }
        }

        var native = PytylikiBenchmarkStats()
        let status = samples.withUnsafeBufferPointer { buffer in
            pytyliki_benchmark_analyze(buffer.baseAddress, buffer.count, &native)
        }
        guard status == 0 else { throw BenchmarkSummaryError.cAnalysisFailed }

        let summary = Self(
            sampleCount: Int(native.sample_count), minimum: native.minimum, maximum: native.maximum,
            mean: native.mean, median: native.median, p90: native.p90, p95: native.p95, p99: native.p99,
            sampleStandardDeviation: native.sample_standard_deviation,
            coefficientOfVariation: native.coefficient_of_variation,
            medianAbsoluteDeviation: native.median_absolute_deviation
        )
        try summary.validate()
        return summary
    }

    public static func decodeValidated(from data: Data) throws -> Self {
        let value = try JSONDecoder().decode(Self.self, from: data)
        try value.validate()
        return value
    }
}
