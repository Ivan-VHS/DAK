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

            Path brokenData = temporary.resolve("broken-data");
            Files.createDirectories(brokenData);
            Files.writeString(brokenData.resolve("signatures.local"), "this-is-not-a-valid-signature\\n");
            System.setProperty("dak.bav.data", brokenData.toString());
            try {
                new SignatureCatalog();
                throw new AssertionError("malformed persisted local feed was silently ignored");
            } catch (java.io.IOException expected) {
                // A corrupt local feed must stop a scan rather than produce a false clear result.
            } finally {
                System.setProperty("dak.bav.data", temporary.resolve("data").toString());
            }

            Path linkedData = temporary.resolve("linked-data");
            Files.createDirectories(linkedData);
            Path externalFeed = temporary.resolve("external-feed.txt");
            Files.writeString(externalFeed, "hex:42415621|HIGH|external marker\\n");
            try {
                Files.createSymbolicLink(linkedData.resolve("signatures.local"), externalFeed);
                System.setProperty("dak.bav.data", linkedData.toString());
                try {
                    new SignatureCatalog();
                    throw new AssertionError("symbolic-link signature feed was accepted");
                } catch (java.io.IOException expected) {
                    // Signature storage must not be redirected through a symlink.
                }
            } catch (UnsupportedOperationException | java.nio.file.FileSystemException ignored) {
                // Some test hosts do not permit symbolic-link creation.
            } finally {
                System.setProperty("dak.bav.data", temporary.resolve("data").toString());
            }

            System.out.println("BAV byte-pattern self-test: PASS (boundary matching, negative, invalid import, corrupt-feed fail-closed, symlink rejection)");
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
