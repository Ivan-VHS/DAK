import XCTest
@testable import DuckKernelBridge

final class RepoBridgeTests: XCTestCase {
    func testMemoryAndBootMetadataBounds() {
        XCTAssertTrue(DuckKernelBridge.isValidMemoryRange(base: 0x2000, length: 0x1000, limit: 0x10000, pageSize: 0x1000))
        XCTAssertFalse(DuckKernelBridge.isValidMemoryRange(base: 0x2001, length: 0x1000, limit: 0x10000, pageSize: 0x1000))
        XCTAssertTrue(DuckKernelBridge.isValidBootArgument("root=UUID-abc,quiet"))
        XCTAssertFalse(DuckKernelBridge.isValidBootArgument("root=/tmp"))
    }
}
