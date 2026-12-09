import XCTest
@testable import DAKBootEvidenceSwift

final class BootEvidenceTests: XCTestCase {
    func testRecognizesExactStage1Marker() {
        XCTAssertEqual(
            BootEvidence.inspect(serialLog: "firmware ready\r\nDAK_BOOT_OK stage=1\r\n"),
            .stage1Marker
        )
    }

    func testDoesNotPromoteLaterStagesOrLookalikes() {
        XCTAssertEqual(
            BootEvidence.inspect(serialLog: "DAK_BOOT_OK stage=2"),
            .malformedMarker(line: 1, text: "DAK_BOOT_OK stage=2")
        )
    }

    func testDuplicateMarkerIsReported() {
        XCTAssertEqual(
            BootEvidence.inspect(serialLog: "DAK_BOOT_OK stage=1\nDAK_BOOT_OK stage=1"),
            .duplicateStage1Markers(count: 2)
        )
    }

    func testMissingMarkerIsNotSuccess() {
        XCTAssertEqual(BootEvidence.inspect(serialLog: "Limine loaded\nDAK kernel started?"), .noMarker)
    }

    func testMalformedMarkerUsesPhysicalLineNumberAfterBlankLines() {
        XCTAssertEqual(
            BootEvidence.inspect(serialLog: "\n\nDAK_BOOT_OK stage=2"),
            .malformedMarker(line: 3, text: "DAK_BOOT_OK stage=2")
        )
    }
}
