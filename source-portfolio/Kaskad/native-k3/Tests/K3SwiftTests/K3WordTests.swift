import XCTest
@testable import K3Swift

final class K3WordTests: XCTestCase {
    func testStrictCanonicalGroupsAndImplicitZero() throws {
        let word = try K3Word.parse("5k0k")
        XCTAssertEqual(word.coefficients, [5, 0])
        XCTAssertTrue(word.hasImplicitTrailingZero)
        XCTAssertEqual(word.canonical, "5k0k")
        XCTAssertEqual(word.integerValue, 5_000_000)
    }

    func testStrictModeRejectsPaddedAndExplicitTrailingZero() {
        XCTAssertThrowsError(try K3Word.parse("05k"))
        XCTAssertThrowsError(try K3Word.parse("5k00k"))
        XCTAssertThrowsError(try K3Word.parse("5k0"))
    }

    func testPaddedModePreservesWidthsAndCanonicalizes() throws {
        let word = try K3Word.parse("5k00k", mode: .padded)
        XCTAssertEqual(word.coefficients, [5, 0])
        XCTAssertEqual(word.sourceWidths, [1, 2])
        XCTAssertEqual(word.canonical, "5k0k")
        XCTAssertEqual(word.integerValue, 5_000_000)
    }

    func testPaddedExplicitFinalZeroBecomesCanonicalSeparator() throws {
        let word = try K3Word.parse("5k000", mode: .padded)
        XCTAssertEqual(word.canonical, "5k")
        XCTAssertEqual(word.integerValue, 5_000)
    }

    func testZeroAndOverflow() throws {
        XCTAssertEqual(try K3Word.parse("0").integerValue, 0)
        XCTAssertNil(try K3Word.parse("999k999k999k999k999k999k999k999k").integerValue)
    }

    func testRejectsEmbeddedNulInsteadOfSilentlyTruncating() {
        let source = String(decoding: [0x35, 0x00, 0x6b], as: UTF8.self)
        XCTAssertThrowsError(try K3Word.parse(source))
    }

    func testRejectsNonASCIISourceBytes() {
        XCTAssertThrowsError(try K3Word.parse("5k３"))
    }

    func testRejectsTextBeyondNativeBufferLimit() {
        XCTAssertThrowsError(try K3Word.parse(String(repeating: "9", count: 256)))
    }

    func testLengthAwareParserDoesNotChangeStrictStringSemantics() throws {
        let word = try K3Word.parse("5k")
        XCTAssertEqual(word.canonical, "5k")
        XCTAssertEqual(word.integerValue, 5_000)
    }
}
