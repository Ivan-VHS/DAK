package ai.duckos.beelzebub;

import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Comparator;

/** Standalone regression entry point for bounded PE inspection. */
public final class PeInspectorSelfTest {
    private PeInspectorSelfTest() { }

    public static void main(String[] args) throws Exception {
        Path temporary = Files.createTempDirectory("bav-pe-self-test-");
        try {
            PeInspector.selfTest(temporary);
            System.out.println("BAV PE inspection self-test: PASS (non-PE, malformed header, high-entropy section)");
        } finally {
            try (var paths = Files.walk(temporary)) {
                paths.sorted(Comparator.reverseOrder()).forEach(path -> {
                    try { Files.deleteIfExists(path); }
                    catch (Exception ignored) { }
                });
            }
        }
    }
}
