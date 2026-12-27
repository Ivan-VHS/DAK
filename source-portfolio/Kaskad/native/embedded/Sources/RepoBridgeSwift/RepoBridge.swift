import RepoBridgeC

/// Checks K3 coefficient bounds only. It does not evaluate claims or establish a proof.
public enum KaskadK3Bridge {
    public static func isValidCoefficientSequence(_ groups: [UInt16]) -> Bool {
        groups.withUnsafeBufferPointer { k3_group_sequence_valid($0.baseAddress, $0.count) != 0 }
    }
}
