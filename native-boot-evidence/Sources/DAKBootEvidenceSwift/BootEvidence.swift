import DAKBootEvidenceCore

public enum BootEvidenceStatus: Equatable, Sendable {
    case noMarker
    case stage1Marker
    case duplicateStage1Markers(count: Int)
    case malformedMarker(line: Int, text: String)
}

public enum BootEvidence {
    /// Inspects captured serial text only. A marker records the Stage 1 handoff
    /// point; it does not prove that a process kernel or desktop has started.
    public static func inspect(serialLog: String) -> BootEvidenceStatus {
        var accepted = 0
        let lines = serialLog.split(omittingEmptySubsequences: false, whereSeparator: \.isNewline)

        for (offset, line) in lines.enumerated() {
            let text = String(line)
            let isStage1 = text.withCString { pointer in
                dak_boot_evidence_is_stage1(pointer, text.utf8.count) == 1
            }
            if isStage1 {
                accepted += 1
                continue
            }
            if text.hasPrefix("DAK_BOOT_OK") {
                return .malformedMarker(line: offset + 1, text: text)
            }
        }

        if accepted == 0 { return .noMarker }
        if accepted == 1 { return .stage1Marker }
        return .duplicateStage1Markers(count: accepted)
    }
}
