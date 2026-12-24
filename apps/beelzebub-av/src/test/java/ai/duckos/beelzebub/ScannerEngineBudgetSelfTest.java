package ai.duckos.beelzebub;

import java.nio.file.Files;
import java.nio.file.Path;
import java.time.Duration;
import java.util.Comparator;
import java.util.concurrent.atomic.AtomicBoolean;

/** Regression coverage for incomplete scan reporting and resource-budget enforcement. */
public final class ScannerEngineBudgetSelfTest {
    private ScannerEngineBudgetSelfTest() { }

    public static void main(String[] args) throws Exception {
        Path temporary = Files.createTempDirectory("bav-scan-budget-self-test-");
        String previousData = System.getProperty("duckos.beelzebub.data");
        System.setProperty("duckos.beelzebub.data", temporary.resolve("data").toString());
        try {
            SignatureCatalog signatures = new SignatureCatalog();
            testVisitedEntryLimit(temporary, signatures);
            testFileCountLimit(temporary, signatures);
            testTotalByteLimit(temporary, signatures);
            testWallClockTimeout(temporary, signatures);
            testCancellation(temporary, signatures);
            testSkippedFilesAreIncomplete(temporary, signatures);
            System.out.println("BAV scan-budget self-test: PASS (entry/file/byte/time limits, cancellation, incomplete coverage)");
        } finally {
            if (previousData == null) {
                System.clearProperty("duckos.beelzebub.data");
            } else {
                System.setProperty("duckos.beelzebub.data", previousData);
            }
            try (var paths = Files.walk(temporary)) {
                paths.sorted(Comparator.reverseOrder()).forEach(path -> {
                    try {
                        Files.deleteIfExists(path);
                    } catch (Exception ignored) {
                        // Test cleanup only.
                    }
                });
            }
        }
    }

    private static void testVisitedEntryLimit(Path temporary, SignatureCatalog signatures) throws Exception {
        Path root = Files.createDirectory(temporary.resolve("entry-limit"));
        writeFiles(root, 4, "entry");
        ScannerEngine.Limits limits = limits(1024, 4096, 100, 3, Duration.ofMinutes(1));
        ScanResult result = new ScannerEngine(signatures, limits).scan(root, new AtomicBoolean(false), null);
        assertEquals(2L, result.filesScanned(), "visited-entry limit scanned more than the allowed entries");
        assertTrue(result.budgetExceeded(), "visited-entry limit was not reported");
        assertFalse(result.coverageComplete(), "entry-limited scan was reported complete");
    }

    private static void testFileCountLimit(Path temporary, SignatureCatalog signatures) throws Exception {
        Path root = Files.createDirectory(temporary.resolve("file-limit"));
        writeFiles(root, 4, "file");
        ScannerEngine.Limits limits = limits(1024, 4096, 1, 100, Duration.ofMinutes(1));
        ScanResult result = new ScannerEngine(signatures, limits).scan(root, new AtomicBoolean(false), null);
        assertEquals(1L, result.filesScanned(), "file-count limit was not enforced");
        assertTrue(result.budgetExceeded(), "file-count limit was not reported");
        assertFalse(result.coverageComplete(), "file-limited scan was reported complete");
    }

    private static void testTotalByteLimit(Path temporary, SignatureCatalog signatures) throws Exception {
        Path root = Files.createDirectory(temporary.resolve("byte-limit"));
        Files.write(root.resolve("large.bin"), new byte[8]);
        ScannerEngine.Limits limits = limits(16, 4, 10, 100, Duration.ofMinutes(1));
        ScanResult result = new ScannerEngine(signatures, limits).scan(root, new AtomicBoolean(false), null);
        assertEquals(0L, result.filesScanned(), "scanner read a file beyond the total-byte budget");
        assertEquals(0L, result.bytesScanned(), "byte counter exceeded or ignored the configured budget");
        assertTrue(result.budgetExceeded(), "total-byte limit was not reported");
        assertFalse(result.coverageComplete(), "byte-limited scan was reported complete");
    }

    private static void testWallClockTimeout(Path temporary, SignatureCatalog signatures) throws Exception {
        Path root = Files.createDirectory(temporary.resolve("time-limit"));
        writeFiles(root, 2, "timeout");
        ScannerEngine.Limits limits = limits(1024, 4096, 10, 100, Duration.ZERO);
        ScanResult result = new ScannerEngine(signatures, limits).scan(root, new AtomicBoolean(false), null);
        assertTrue(result.timedOut(), "zero-duration scan did not time out");
        assertTrue(result.budgetExceeded(), "timeout did not set budget_exceeded");
        assertFalse(result.coverageComplete(), "timed-out scan was reported complete");
    }

    private static void testCancellation(Path temporary, SignatureCatalog signatures) throws Exception {
        Path root = Files.createDirectory(temporary.resolve("cancelled"));
        writeFiles(root, 2, "cancel");
        AtomicBoolean cancelled = new AtomicBoolean(true);
        ScanResult result = new ScannerEngine(signatures, limits(1024, 4096, 10, 100, Duration.ofMinutes(1)))
                .scan(root, cancelled, null);
        assertTrue(result.cancelled(), "pre-cancelled scan lost its cancellation state");
        assertFalse(result.coverageComplete(), "cancelled scan was reported complete");
    }

    private static void testSkippedFilesAreIncomplete(Path temporary, SignatureCatalog signatures) throws Exception {
        Path root = Files.createDirectory(temporary.resolve("oversized"));
        Files.write(root.resolve("over-limit.bin"), new byte[8]);
        ScannerEngine.Limits limits = limits(4, 4096, 10, 100, Duration.ofMinutes(1));
        ScanResult result = new ScannerEngine(signatures, limits).scan(root, new AtomicBoolean(false), null);
        assertEquals(0L, result.filesScanned(), "oversized file was unexpectedly inspected");
        assertEquals(1L, result.skipped(), "oversized file was not counted as skipped");
        assertTrue(result.budgetExceeded(), "per-file size limit was not reported");
        assertFalse(result.coverageComplete(), "scan with an oversized file was reported complete");
    }

    private static ScannerEngine.Limits limits(
            long maxFileBytes,
            long maxTotalBytes,
            int maxFiles,
            int maxEntries,
            Duration maxDuration
    ) {
        return new ScannerEngine.Limits(maxFileBytes, maxTotalBytes, maxFiles, maxEntries, 64, maxDuration);
    }

    private static void writeFiles(Path root, int count, String prefix) throws Exception {
        for (int index = 0; index < count; index++) {
            Files.writeString(root.resolve(prefix + "-" + index + ".bin"), "sample-" + index);
        }
    }

    private static void assertTrue(boolean condition, String message) {
        if (!condition) {
            throw new AssertionError(message);
        }
    }

    private static void assertFalse(boolean condition, String message) {
        assertTrue(!condition, message);
    }

    private static void assertEquals(long expected, long actual, String message) {
        if (expected != actual) {
            throw new AssertionError(message + ": expected " + expected + ", got " + actual);
        }
    }
}
