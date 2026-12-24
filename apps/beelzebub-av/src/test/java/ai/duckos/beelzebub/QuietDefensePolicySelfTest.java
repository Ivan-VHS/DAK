package ai.duckos.beelzebub;

/** Dependency-free regression tests for the conservative BAV response policy. */
public final class QuietDefensePolicySelfTest {
    private QuietDefensePolicySelfTest() { }

    public static void main(String[] args) {
        expect(QuietDefensePolicy.Action.NO_LOCAL_MATCH,
                context(QuietDefensePolicy.Verdict.NO_FINDING, QuietDefensePolicy.Evidence.NONE,
                        true, true, true, false, false, false),
                "complete scan with no local match");
        expect(QuietDefensePolicy.Action.REVIEW_REQUIRED,
                context(QuietDefensePolicy.Verdict.NO_FINDING, QuietDefensePolicy.Evidence.NONE,
                        false, true, true, false, false, false),
                "incomplete scan");
        expect(QuietDefensePolicy.Action.REVIEW_REQUIRED,
                context(QuietDefensePolicy.Verdict.SUSPICIOUS, QuietDefensePolicy.Evidence.HEURISTIC,
                        true, true, true, false, false, false),
                "heuristic finding");
        expect(QuietDefensePolicy.Action.REVIEW_REQUIRED,
                context(QuietDefensePolicy.Verdict.SUSPICIOUS, QuietDefensePolicy.Evidence.UNSIGNED_LOCAL_INDICATOR,
                        true, true, true, false, false, false),
                "unsigned local indicator");
        expect(QuietDefensePolicy.Action.TEST_SIGNAL,
                context(QuietDefensePolicy.Verdict.TEST_SIGNAL, QuietDefensePolicy.Evidence.EICAR_TEST,
                        true, true, true, false, false, false),
                "EICAR test marker");
        expect(QuietDefensePolicy.Action.CONFIRMED_THREAT_REVIEW,
                context(QuietDefensePolicy.Verdict.MALICIOUS, QuietDefensePolicy.Evidence.SIGNED_FEED_MATCH,
                        true, true, true, false, false, false),
                "confirmed detection without response request");
        expect(QuietDefensePolicy.Action.QUARANTINE_REQUIRES_APPROVAL,
                context(QuietDefensePolicy.Verdict.MALICIOUS, QuietDefensePolicy.Evidence.ENGINE_CONFIRMED,
                        true, true, true, true, false, false),
                "quarantine requires explicit approval");
        expect(QuietDefensePolicy.Action.DENY_MISSING_CAPABILITY,
                context(QuietDefensePolicy.Verdict.MALICIOUS, QuietDefensePolicy.Evidence.SIGNED_FEED_MATCH,
                        true, true, true, true, true, false),
                "quarantine without capability");
        expect(QuietDefensePolicy.Action.USERSPACE_QUARANTINE_READY,
                context(QuietDefensePolicy.Verdict.MALICIOUS, QuietDefensePolicy.Evidence.ENGINE_CONFIRMED,
                        true, true, true, true, true, true),
                "approved user-space quarantine");
        expect(QuietDefensePolicy.Action.REVIEW_REQUIRED,
                context(QuietDefensePolicy.Verdict.MALICIOUS, QuietDefensePolicy.Evidence.ENGINE_CONFIRMED,
                        true, true, false, true, true, true),
                "stale evidence");
        expect(QuietDefensePolicy.Action.REVIEW_REQUIRED,
                context(QuietDefensePolicy.Verdict.MALICIOUS, QuietDefensePolicy.Evidence.ENGINE_CONFIRMED,
                        true, false, true, true, true, true),
                "invalid policy");
        expect(QuietDefensePolicy.Action.REVIEW_REQUIRED, null, "null decision input");
        System.out.println("BAV quiet-defense policy self-test: PASS");
    }

    private static QuietDefensePolicy.Context context(
            QuietDefensePolicy.Verdict verdict,
            QuietDefensePolicy.Evidence evidence,
            boolean complete,
            boolean policyValid,
            boolean fresh,
            boolean quarantineRequested,
            boolean approved,
            boolean capability
    ) {
        return new QuietDefensePolicy.Context(verdict, evidence, complete, policyValid, fresh,
                quarantineRequested, approved, capability);
    }

    private static void expect(QuietDefensePolicy.Action expected,
                               QuietDefensePolicy.Context context,
                               String scenario) {
        QuietDefensePolicy.Decision actual = QuietDefensePolicy.evaluate(context);
        if (actual.action() != expected) {
            throw new AssertionError(scenario + ": expected " + expected + ", got " + actual.action());
        }
    }
}
