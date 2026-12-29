import Foundation
import XCTest
@testable import PytylikiSwift

final class BenchmarkSummaryTests: XCTestCase {
    private func fixture(
        sampleCount: Int = 5,
        minimum: Double = 1,
        maximum: Double = 5,
        mean: Double = 3,
        median: Double = 3,
        p90: Double = 5,
        p95: Double = 5,
        p99: Double = 5
    ) -> Data {
        let object: [String: Any] = [
            "sample_count": sampleCount,
            "minimum": minimum,
            "maximum": maximum,
            "mean": mean,
            "median": median,
            "p90": p90,
            "p95": p95,
            "p99": p99,
            "sample_standard_deviation": 1.58,
            "coefficient_of_variation": 0.526,
            "median_absolute_deviation": 1
        ]
        return try! JSONSerialization.data(withJSONObject: object)
    }

    func testC11CoreAnalyzesSamplesThroughSwiftABI() throws {
        let summary = try BenchmarkSummary.analyze(samples: [1, 2, 3, 4, 5])
        XCTAssertEqual(summary.sampleCount, 5)
        XCTAssertEqual(summary.mean, 3, accuracy: 0.000_001)
        XCTAssertEqual(summary.median, 3)
        XCTAssertEqual(summary.p90, 5)
    }

    func testC11CoreRejectsInvalidSampleInputWithStableErrors() {
        XCTAssertThrowsError(try BenchmarkSummary.analyze(samples: [])) {
            XCTAssertEqual($0 as? BenchmarkSummaryError, .emptySampleSet)
        }
        XCTAssertThrowsError(try BenchmarkSummary.analyze(samples: [1, .nan])) {
            XCTAssertEqual($0 as? BenchmarkSummaryError, .nonFiniteSample(1))
        }
        XCTAssertThrowsError(try BenchmarkSummary.analyze(samples: [-1, 2])) {
            XCTAssertEqual($0 as? BenchmarkSummaryError, .negativeSample(0))
        }
        XCTAssertThrowsError(try BenchmarkSummary.analyze(samples: Array(repeating: 1, count: 100_001))) {
            XCTAssertEqual($0 as? BenchmarkSummaryError, .invalidSampleCount)
        }
    }

    func testValidCStatisticsEnvelopeDecodes() throws {
        let value = try BenchmarkSummary.decodeValidated(from: fixture())
        XCTAssertEqual(value.sampleCount, 5)
        XCTAssertEqual(value.median, 3)
    }

    func testRejectsEmptySampleSet() {
        XCTAssertThrowsError(try BenchmarkSummary.decodeValidated(from: fixture(sampleCount: 0)))
    }

    func testRejectsInconsistentPercentiles() {
        XCTAssertThrowsError(try BenchmarkSummary.decodeValidated(from: fixture(p90: 2, p95: 4, p99: 5))) { error in
            XCTAssertEqual(error as? BenchmarkSummaryError, .inconsistentPercentiles)
        }
    }

    func testRejectsMeanOutsideObservedRange() {
        XCTAssertThrowsError(try BenchmarkSummary.decodeValidated(from: fixture(mean: 8))) { error in
            XCTAssertEqual(error as? BenchmarkSummaryError, .meanOutsideRange)
        }
    }
}
