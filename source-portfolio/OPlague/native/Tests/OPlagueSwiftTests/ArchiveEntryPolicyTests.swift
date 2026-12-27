import XCTest
@testable import OPlagueSwift

final class ArchiveEntryPolicyTests: XCTestCase {
    private let limits = ArchiveLimits(maxEntries: 100, maxEntryBytes: 1_000, maxTotalBytes: 10_000)

    func testAcceptsBoundedRelativeEntry() throws {
        try ArchiveEntryPolicy.validate(
            path: "drivers/vendor/device.inf", uncompressedBytes: 256,
            priorTotalBytes: 512, entryIndex: 3, limits: limits
        )
    }

    func testRejectsParentTraversal() {
        XCTAssertThrowsError(try ArchiveEntryPolicy.validate(
            path: "drivers/../../payload.dll", uncompressedBytes: 10,
            priorTotalBytes: 0, entryIndex: 0, limits: limits
        )) { XCTAssertEqual($0 as? ArchiveEntryViolation, .traversalOrEmptyComponent) }
    }

    func testRejectsAbsoluteAndDriveQualifiedPaths() {
        for path in ["/windows/system32/a.sys", "C:/windows/a.sys"] {
            XCTAssertThrowsError(try ArchiveEntryPolicy.validate(
                path: path, uncompressedBytes: 10, priorTotalBytes: 0,
                entryIndex: 0, limits: limits
            ))
        }
    }

    func testRejectsBackslashAndAlternateDataStreams() {
        for path in ["folder\\payload.sys", "folder/payload.sys:stream"] {
            XCTAssertThrowsError(try ArchiveEntryPolicy.validate(
                path: path, uncompressedBytes: 10, priorTotalBytes: 0,
                entryIndex: 0, limits: limits
            )) { XCTAssertEqual($0 as? ArchiveEntryViolation, .unsupportedPathByte) }
        }
    }

    func testRejectsAggregateLimitWithoutIntegerOverflow() {
        XCTAssertThrowsError(try ArchiveEntryPolicy.validate(
            path: "large.bin", uncompressedBytes: 9_001,
            priorTotalBytes: 1_000, entryIndex: 0,
            limits: ArchiveLimits(maxEntries: 10, maxEntryBytes: UInt64.max, maxTotalBytes: 10_000)
        )) { XCTAssertEqual($0 as? ArchiveEntryViolation, .totalSizeExceeded) }
    }

    func testRejectsEntryIndexOutsideLimit() {
        XCTAssertThrowsError(try ArchiveEntryPolicy.validate(
            path: "file.bin", uncompressedBytes: 1,
            priorTotalBytes: 0, entryIndex: 100, limits: limits
        )) { XCTAssertEqual($0 as? ArchiveEntryViolation, .entryCountExceeded) }
    }
}