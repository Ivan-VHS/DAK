import XCTest
@testable import KaskadK3Bridge

final class RepoBridgeTests: XCTestCase {
    func testCoefficientBoundsPreserveZerosAndOrder() {
        XCTAssertTrue(KaskadK3Bridge.isValidCoefficientSequence([0, 7, 700, 999]))
        XCTAssertFalse(KaskadK3Bridge.isValidCoefficientSequence([7, 1000]))
        XCTAssertFalse(KaskadK3Bridge.isValidCoefficientSequence([]))
    }
}
