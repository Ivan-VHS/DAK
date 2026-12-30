import XCTest
@testable import VentuEmbeddedDSPBridge

final class RepoBridgeTests: XCTestCase {
    func testDeterministicSaturatingGain() throws {
        XCTAssertEqual(try VentuEmbeddedDSPBridge.applyGain(sample: 1000, gainQ15: 32768), 1000)
        XCTAssertEqual(try VentuEmbeddedDSPBridge.applyGain(sample: 20000, gainQ15: 131072), Int16.max)
        XCTAssertThrowsError(try VentuEmbeddedDSPBridge.applyGain(sample: 1, gainQ15: -1))
    }
}
