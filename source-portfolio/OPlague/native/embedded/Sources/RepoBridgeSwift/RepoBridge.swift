import RepoBridgeC

/// Checks evidence bytes before they enter a terminal-oriented report. It never executes a payload.
public enum OPlagueEvidenceBridge {
    public static func isSafeReportText(_ bytes: [UInt8]) -> Bool {
        bytes.withUnsafeBufferPointer { opl_evidence_text_is_safe($0.baseAddress, $0.count) != 0 }
    }
}
