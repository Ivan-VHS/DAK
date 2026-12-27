import K3Core

public enum K3ImportMode: Sendable { case strict, padded }
public enum K3ParseError: Error, Equatable { case invalidSyntax, canonicalizationFailed }
public struct K3Word: Sendable, Equatable {
    public let coefficients: [UInt16]
    public let sourceWidths: [UInt8]
    public let hasImplicitTrailingZero: Bool
    public let canonical: String
    public let integerValue: UInt64?

    public static func parse(_ source: String, mode: K3ImportMode = .strict) throws -> K3Word {
        let byteCount = source.utf8.count
        var native = K3Value()
        let parsed = source.withCString {
            k3_parse_n($0, byteCount, mode == .strict ? 0 : 1, &native)
        }
        guard parsed == 0 else { throw K3ParseError.invalidSyntax }

        let count = Int(k3_group_count(&native))
        let coefficients = (0..<count).map { UInt16(k3_group_at(&native, $0)) }
        let widths = (0..<count).map { UInt8(k3_group_width_at(&native, $0)) }
        var output = [CChar](repeating: 0, count: 256)
        let canonicalStatus = output.withUnsafeMutableBufferPointer { buffer in
            k3_canonicalize(&native, buffer.baseAddress, buffer.count)
        }
        guard canonicalStatus == 0 else { throw K3ParseError.canonicalizationFailed }

        let canonical = output.withUnsafeBufferPointer { String(cString: $0.baseAddress!) }
        var numeric: UInt64 = 0
        let numericStatus = k3_to_uint64(&native, &numeric)
        return K3Word(
            coefficients: coefficients,
            sourceWidths: widths,
            hasImplicitTrailingZero: k3_has_implicit_trailing_zero(&native) == 1,
            canonical: canonical,
            integerValue: numericStatus == 0 ? numeric : nil
        )
    }
}
