import RepoBridgeC

/// Bounded native helpers for processor and memory evidence. This API performs no hardware writes.
public enum PytylikiEmbeddedBridge {
    public static func isValidRange(capacity: UInt64, offset: UInt64, length: UInt64) -> Bool {
        pty_embedded_range_valid(capacity, offset, length) != 0
    }

    public static func firstIndex(of value: UInt8, in bytes: [UInt8]) -> Int? {
        let found = bytes.withUnsafeBufferPointer { buffer in
            pty_embedded_find_byte(buffer.baseAddress, buffer.count, value)
        }
        return found >= 0 ? Int(found) : nil
    }
}
