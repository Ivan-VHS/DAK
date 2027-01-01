package ai.duckos.beelzebub;

/**
 * Conservative response policy shared by BAV's user-space reports and the
 * DAK Reaper reference contract. This class returns a decision only; it never
 * moves, deletes, executes, or blocks a file or process.
 */
public final class QuietDefensePolicy {
    private QuietDefensePolicy() { }

    public enum Verdict {
        NO_FINDING, TEST_SIGNAL, SUSPICIOUS, MALICIOUS, INDETERMINATE
    }

    public enum Evidence {
        NONE, EICAR_TEST, HEURISTIC, UNSIGNED_LOCAL_INDICATOR,
        SIGNED_FEED_MATCH, ENGINE_CONFIRMED
    }

    public enum Action {
        NO_LOCAL_MATCH,
        TEST_SIGNAL,
        REVIEW_REQUIRED,
        CONFIRMED_THREAT_REVIEW,
        QUARANTINE_REQUIRES_APPROVAL,
        DENY_MISSING_CAPABILITY,
        USERSPACE_QUARANTINE_READY
    }

    public record Context(
            Verdict verdict,
            Evidence evidence,
            boolean coverageComplete,
            boolean policyValid,
            boolean evidenceFresh,
            boolean quarantineRequested,
            boolean operatorApproved,
            boolean quarantineCapabilityGranted
    ) { }

    public record Decision(Action action, String code, String reason) { }

    public static Decision evaluate(Context context) {
        if (context == null || context.verdict() == null || context.evidence() == null) {
            return review("BAV-QD-001", "Decision input is missing or malformed.");
        }
        if (!context.coverageComplete()) {
            return review("BAV-QD-002", "Scan coverage is incomplete; no clean conclusion is available.");
        }
        if (!context.policyValid()) {
            return review("BAV-QD-003", "The active policy is invalid, unavailable, or not current.");
        }

        if (context.verdict() == Verdict.NO_FINDING && context.evidence() == Evidence.NONE) {
            return new Decision(Action.NO_LOCAL_MATCH, "BAV-QD-100",
                    "No match in the configured local ruleset; this is not a vendor-grade clean verdict.");
        }
        if (context.verdict() == Verdict.TEST_SIGNAL && context.evidence() == Evidence.EICAR_TEST) {
            return new Decision(Action.TEST_SIGNAL, "BAV-QD-101",
                    "A standard antivirus test marker was found; it is not classified as live malware.");
        }
        if (context.verdict() == Verdict.SUSPICIOUS &&
                (context.evidence() == Evidence.HEURISTIC ||
                        context.evidence() == Evidence.UNSIGNED_LOCAL_INDICATOR)) {
            return review("BAV-QD-110", "Heuristic or unsigned local evidence requires human review.");
        }

        boolean confirmedEvidence = context.evidence() == Evidence.SIGNED_FEED_MATCH ||
                context.evidence() == Evidence.ENGINE_CONFIRMED;
        if (context.verdict() == Verdict.MALICIOUS && confirmedEvidence) {
            if (!context.evidenceFresh()) {
                return review("BAV-QD-120", "Confirmed evidence is stale; refresh the evidence before response.");
            }
            if (!context.quarantineRequested()) {
                return new Decision(Action.CONFIRMED_THREAT_REVIEW, "BAV-QD-121",
                        "A confirmed detection is recorded; no quarantine action was requested.");
            }
            if (!context.operatorApproved()) {
                return new Decision(Action.QUARANTINE_REQUIRES_APPROVAL, "BAV-QD-122",
                        "Quarantine requires an explicit operator approval.");
            }
            if (!context.quarantineCapabilityGranted()) {
                return new Decision(Action.DENY_MISSING_CAPABILITY, "BAV-QD-123",
                        "The caller has no explicit DAK quarantine capability.");
            }
            return new Decision(Action.USERSPACE_QUARANTINE_READY, "BAV-QD-124",
                    "User-space quarantine may proceed through BAV's separately validated recovery workflow.");
        }

        return review("BAV-QD-199", "Evidence and verdict do not form an approved response combination.");
    }

    private static Decision review(String code, String reason) {
        return new Decision(Action.REVIEW_REQUIRED, code, reason);
    }
}
