import RepoBridgeC

/// Offline, deterministic Q15 gain helper. It does not open an audio device or run a live engine.
public enum VentuEmbeddedDSPBridge {
    public enum BridgeError: Error { case invalidArgument }

    public static func applyGain(sample: Int16, gainQ15: Int32) throws -> Int16 {
        var output: Int16 = 0
        guard ventu_gain_q15(sample, gainQ15, &output) == 0 else { throw BridgeError.invalidArgument }
        return output
    }
}
