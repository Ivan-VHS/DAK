import XCTest
@testable import PytylikiEmbeddedBridge

final class RepoBridgeTests: XCTestCase {
    func testBoundedRangeAndSearch() {
        XCTAssertTrue(PytylikiEmbeddedBridge.isValidRange(capacity: 64, offset: 8, length: 16))
        XCTAssertFalse(PytylikiEmbeddedBridge.isValidRange(capacity: 64, offset: 63, length: 2))
        XCTAssertEqual(PytylikiEmbeddedBridge.firstIndex(of: 23, in: [4, 8, 15, 16, 23]), 4)
        XCTAssertNil(PytylikiEmbeddedBridge.firstIndex(of: 7, in: [4, 8, 15]))
    }
}
