package ai.duckos.beelzebub;

import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Comparator;

/** Regression coverage for authenticated, reversible quarantine storage. */
public final class QuarantineSelfTest {
    private QuarantineSelfTest() { }

    public static void main(String[] args) throws Exception {
        Path temporary = Files.createTempDirectory("bav-quarantine-self-test-");
        String previous = System.getProperty("dak.bav.data");
        System.setProperty("dak.bav.data", temporary.resolve("data").toString());
        try {
            String payload = "BAV quarantine reversible payload — do not store this in plaintext";
            Path source = temporary.resolve("payload.txt");
            Files.writeString(source, payload, StandardCharsets.UTF_8);
            QuarantineService service = new QuarantineService();
            QuarantineService.Entry entry = service.quarantine(source);
            if (Files.exists(source)) throw new AssertionError("source remained after quarantine");

            Path blob = AppPaths.quarantine().resolve(entry.id() + ".blob");
            byte[] encrypted = Files.readAllBytes(blob);
            if (encrypted.length < 33 || encrypted[0] != 'B' || encrypted[1] != 'A'
                    || new String(encrypted, StandardCharsets.UTF_8).contains(payload) || encrypted[4] != '2') {
                throw new AssertionError("quarantine blob is not encrypted chunked BAVQ2 data");
            }
            if (service.list().stream().noneMatch(item -> item.id().equals(entry.id()))) {
                throw new AssertionError("encrypted quarantine entry is missing from the ledger");
            }
            Path restored = service.restore(entry.id());
            if (!Files.readString(restored).equals(payload)) throw new AssertionError("restored content mismatch");
            if (Files.exists(blob)) throw new AssertionError("encrypted blob remained after restore");

            byte[] largePayload = new byte[256 * 1024 + 37];
            int randomState = 0x2468ace1;
            for (int i = 0; i < largePayload.length; i++) {
                randomState ^= randomState << 13;
                randomState ^= randomState >>> 17;
                randomState ^= randomState << 5;
                largePayload[i] = (byte) randomState;
            }
            Path largeSource = temporary.resolve("multi-chunk.bin");
            Files.write(largeSource, largePayload);
            QuarantineService.Entry largeEntry = service.quarantine(largeSource);
            Path largeRestore = service.restore(largeEntry.id());
            if (!java.util.Arrays.equals(largePayload, Files.readAllBytes(largeRestore))) {
                throw new AssertionError("multi-chunk authenticated quarantine restore mismatch");
            }

            Path collision = temporary.resolve("collision.txt");
            Files.writeString(collision, "safe existing contents");
            QuarantineService.Entry collisionEntry = service.quarantine(collision);
            Files.writeString(collision, "must not overwrite");
            try {
                service.restore(collisionEntry.id());
                throw new AssertionError("restore overwrote an existing destination");
            } catch (java.io.IOException expected) {
                if (!Files.readString(collision).equals("must not overwrite")) {
                    throw new AssertionError("existing destination was modified");
                }
            }

            Path tamperSource = temporary.resolve("tamper.txt");
            Files.writeString(tamperSource, "authenticated payload");
            QuarantineService.Entry tamperEntry = service.quarantine(tamperSource);
            Path tamperBlob = AppPaths.quarantine().resolve(tamperEntry.id() + ".blob");
            byte[] damaged = Files.readAllBytes(tamperBlob);
            damaged[damaged.length - 5] ^= 0x01;
            Files.write(tamperBlob, damaged);
            try {
                service.restore(tamperEntry.id());
                throw new AssertionError("tampered GCM ciphertext was restored");
            } catch (java.io.IOException expected) {
                if (!Files.exists(tamperBlob)) throw new AssertionError("failed restore destroyed quarantine evidence");
            }

            Path pathSource = temporary.resolve("path-binding.txt");
            Files.writeString(pathSource, "path-bound authenticated payload");
            QuarantineService.Entry pathEntry = service.quarantine(pathSource);
            Path pathMetadata = AppPaths.quarantine().resolve(pathEntry.id() + ".properties");
            java.util.Properties metadata = new java.util.Properties();
            try (var input = Files.newInputStream(pathMetadata)) { metadata.load(input); }
            metadata.setProperty("original", temporary.resolve("redirected.txt").toString());
            try (var output = Files.newOutputStream(pathMetadata)) { metadata.store(output, "modified-path test"); }
            try {
                service.restore(pathEntry.id());
                throw new AssertionError("modified restore path bypassed GCM authentication");
            } catch (java.io.IOException expected) {
                Path pathBlob = AppPaths.quarantine().resolve(pathEntry.id() + ".blob");
                if (!Files.exists(pathBlob)) throw new AssertionError("path-binding failure destroyed quarantine evidence");
            }

            System.out.println("BAV quarantine self-test: PASS (chunked AES-256-GCM, multi-chunk restore, path binding, integrity, collision and tamper rejection)");
        } finally {
            if (previous == null) System.clearProperty("dak.bav.data");
            else System.setProperty("dak.bav.data", previous);
            try (var paths = Files.walk(temporary)) {
                paths.sorted(Comparator.reverseOrder()).forEach(path -> {
                    try { Files.deleteIfExists(path); }
                    catch (Exception ignored) { }
                });
            }
        }
    }
}
