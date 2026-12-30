import XCTest
@testable import OPlagueEvidenceBridge

final class RepoBridgeTests: XCTestCase {
    func testEvidenceTextBoundary() {
        XCTAssertTrue(OPlagueEvidenceBridge.isSafeReportText(Array("PCI\tVEN_1234\n".utf8)))
        XCTAssertFalse(OPlagueEvidenceBridge.isSafeReportText([111, 107, 27, 91]))
        XCTAssertFalse(OPlagueEvidenceBridge.isSafeReportText([97, 0, 98]))
    }
}
