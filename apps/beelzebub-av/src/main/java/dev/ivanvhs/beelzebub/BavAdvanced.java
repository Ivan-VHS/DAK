package dev.ivanvhs.beelzebub;

/**
 * In-process adapter used by the unified BAV launcher.
 * Package placement deliberately keeps the core CLI runner package-private.
 */
public final class BavAdvanced {
    private BavAdvanced() {}

    public static int run(String[] args) {
        return Main.run(args == null ? new String[0] : args.clone());
    }
}
