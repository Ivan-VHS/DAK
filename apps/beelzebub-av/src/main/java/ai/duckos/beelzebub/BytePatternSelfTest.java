package ai.duckos.beelzebub;

import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Comparator;

/** Regression coverage for exact byte signatures across input-buffer boundaries. */
public final class BytePatternSelfTest {
    private BytePatternSelfTest() { }

    public static void main(String[] args) throws Exception {
        Path temporary = Files.createTempDirectory("bav-byte-pattern-self-test-");
        String previousDak = System.getProperty("dak.bav.data");
        String previousLegacy = System.getProperty("duckos.beelzebub.data");
        System.setProperty("dak.bav.data", temporary.resolve("data").toString());
        try {
            Path feed = temporary.resolve("signatures.txt");
            Files.writeString(feed,
                    "# exact local pattern fixture\n"
                    + "hex:42415621|HIGH|BAV boundary marker\n");
            SignatureCatalog catalog = new SignatureCatalog();
            int imported = catalog.importFile(feed);
            if (imported != 1 || catalog.size() != 1) {
                throw new AssertionError("byte signature import count mismatch");
            }

            byte[] content = new byte[70_000];
            for (int i = 0; i < content.length; i++) content[i] = (byte) (i * 31 + 7);
            byte[] marker = {0x42, 0x41, 0x56, 0x21};
            int offset = 65_534;
            System.arraycopy(marker, 0, content, offset, marker.length);
            Path file = temporary.resolve("boundary.bin");
            Files.write(file, content);

            ScanResult.Finding finding = new ScannerEngine(catalog).scanFile(file);
            if (finding == null || !finding.name().equals("Byte-pattern signature: BAV boundary marker")
                    || !finding.severity().equals("HIGH")) {
                throw new AssertionError("byte signature split across the 64 KiB boundary was missed");
            }

            Path clean = temporary.resolve("clean.bin");
            Files.write(clean, new byte[32 * 1024]);
            if (new ScannerEngine(catalog).scanFile(clean) != null) {
                throw new AssertionError("non-matching byte pattern produced a finding");
            }

            Path invalidFeed = temporary.resolve("invalid.txt");
            Files.writeString(invalidFeed, "hex:4G00|HIGH|invalid\n");
            try {
                catalog.importFile(invalidFeed);
                throw new AssertionError("invalid hex pattern was accepted");
            } catch (java.io.IOException expected) {
                // The existing verified catalogue must remain usable after a rejected import.
            }
            if (new ScannerEngine(catalog).scanFile(file) == null) {
                throw new AssertionError("failed import damaged the active byte signature catalogue");
            }

            System.out.println("BAV byte-pattern self-test: PASS (exact match, 64 KiB boundary, negative, invalid-feed rollback)");
        } finally {
            if (previousDak == null) System.clearProperty("dak.bav.data");
            else System.setProperty("dak.bav.data", previousDak);
            if (previousLegacy == null) System.clearProperty("duckos.beelzebub.data");
            else System.setProperty("duckos.beelzebub.data", previousLegacy);
            try (var paths = Files.walk(temporary)) {
                paths.sorted(Comparator.reverseOrder()).forEach(path -> {
                    try { Files.deleteIfExists(path); }
                    catch (Exception ignored) { }
                });
            }
        }
    }
}
