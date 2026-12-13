package ai.duckos.beelzebub;

import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.channels.FileChannel;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.LinkOption;
import java.nio.file.Path;
import java.nio.file.StandardOpenOption;
import java.nio.file.attribute.BasicFileAttributes;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** Bounded, read-only PE structure and section-entropy inspection. */
final class PeInspector {
    private static final int DOS_HEADER_BYTES = 64;
    private static final int COFF_HEADER_BYTES = 20;
    private static final int SECTION_HEADER_BYTES = 40;
    private static final int MAX_SECTIONS = 96;
    private static final long MAX_PE_HEADER_OFFSET = 16L * 1024L * 1024L;
    private static final long MAX_SECTION_SAMPLE_BYTES = 32L * 1024L * 1024L;
    private static final long MAX_TOTAL_SAMPLE_BYTES = 96L * 1024L * 1024L;
    private static final double HIGH_ENTROPY_BITS = 7.20;
    private static final int IMAGE_SCN_MEM_EXECUTE = 0x20000000;

    record Finding(String ruleId, String severity, String message, double entropyBits) { }
    record Inspection(boolean peImage, boolean complete, List<Finding> findings) { }

    private PeInspector() { }

    static Inspection inspect(Path path) throws IOException {
        BasicFileAttributes before = Files.readAttributes(path, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if (!before.isRegularFile() || before.isSymbolicLink()) {
            throw new IOException("PE inspection requires a regular file without symbolic links");
        }
        long expectedSize = before.size();
        List<Finding> findings = new ArrayList<>();
        if (expectedSize < DOS_HEADER_BYTES) return new Inspection(false, true, List.of());

        try (FileChannel channel = FileChannel.open(path, StandardOpenOption.READ, LinkOption.NOFOLLOW_LINKS)) {
            if (channel.size() != expectedSize) throw new IOException("file changed before PE inspection");
            ByteBuffer dos = read(channel, 0L, DOS_HEADER_BYTES);
            if (dos.get(0) != 'M' || dos.get(1) != 'Z') return new Inspection(false, true, List.of());

            long peOffset = Integer.toUnsignedLong(dos.order(ByteOrder.LITTLE_ENDIAN).getInt(0x3c));
            if (peOffset < DOS_HEADER_BYTES || peOffset > MAX_PE_HEADER_OFFSET
                    || peOffset > expectedSize - 4L - COFF_HEADER_BYTES) {
                findings.add(new Finding("BAV-PE-001", "high", "Invalid or out-of-range PE header offset", 0.0));
                verifyUnchanged(path, before, channel);
                return new Inspection(true, false, List.copyOf(findings));
            }

            ByteBuffer signature = read(channel, peOffset, 4);
            if (signature.get(0) != 'P' || signature.get(1) != 'E' || signature.get(2) != 0 || signature.get(3) != 0) {
                return new Inspection(false, true, List.of());
            }

            ByteBuffer coff = read(channel, peOffset + 4L, COFF_HEADER_BYTES).order(ByteOrder.LITTLE_ENDIAN);
            int sectionCount = Short.toUnsignedInt(coff.getShort(2));
            int optionalHeaderSize = Short.toUnsignedInt(coff.getShort(16));
            if (sectionCount < 1 || sectionCount > MAX_SECTIONS || optionalHeaderSize < 2 || optionalHeaderSize > 4096) {
                findings.add(new Finding("BAV-PE-001", "high", "Invalid PE section count or optional-header size", 0.0));
                verifyUnchanged(path, before, channel);
                return new Inspection(true, false, List.copyOf(findings));
            }

            long optionalOffset = peOffset + 4L + COFF_HEADER_BYTES;
            long sectionTableOffset = optionalOffset + optionalHeaderSize;
            long tableBytes = (long) sectionCount * SECTION_HEADER_BYTES;
            if (sectionTableOffset > expectedSize || tableBytes > expectedSize - sectionTableOffset) {
                findings.add(new Finding("BAV-PE-001", "high", "PE section table extends beyond end of file", 0.0));
                verifyUnchanged(path, before, channel);
                return new Inspection(true, false, List.copyOf(findings));
            }

            ByteBuffer optional = read(channel, optionalOffset, 2).order(ByteOrder.LITTLE_ENDIAN);
            int magic = Short.toUnsignedInt(optional.getShort(0));
            if (magic != 0x10b && magic != 0x20b) {
                findings.add(new Finding("BAV-PE-001", "medium", "Unsupported PE optional-header format", 0.0));
                verifyUnchanged(path, before, channel);
                return new Inspection(true, false, List.copyOf(findings));
            }

            long totalSampled = 0L;
            boolean complete = true;
            for (int index = 0; index < sectionCount; index++) {
                long headerOffset = sectionTableOffset + (long) index * SECTION_HEADER_BYTES;
                ByteBuffer section = read(channel, headerOffset, SECTION_HEADER_BYTES).order(ByteOrder.LITTLE_ENDIAN);
                byte[] nameBytes = new byte[8];
                section.position(0);
                section.get(nameBytes);
                String name = sectionName(nameBytes);
                long rawSize = Integer.toUnsignedLong(section.getInt(16));
                long rawPointer = Integer.toUnsignedLong(section.getInt(20));
                int characteristics = section.getInt(36);

                if (rawSize == 0L) continue;
                if (rawPointer > expectedSize || rawSize > expectedSize - rawPointer) {
                    findings.add(new Finding("BAV-PE-001", "high", "PE section " + safeName(name)
                            + " points outside the file", 0.0));
                    complete = false;
                    continue;
                }

                if (isKnownPackerSection(name)) {
                    findings.add(new Finding("BAV-PE-002", "medium", "Packer-related PE section name: " + safeName(name), 0.0));
                }

                boolean executable = (characteristics & IMAGE_SCN_MEM_EXECUTE) != 0;
                if (!executable) continue;
                if (rawSize > MAX_SECTION_SAMPLE_BYTES || totalSampled > MAX_TOTAL_SAMPLE_BYTES - rawSize) {
                    complete = false;
                    continue;
                }
                double entropy = entropy(channel, rawPointer, rawSize);
                totalSampled += rawSize;
                if (entropy >= HIGH_ENTROPY_BITS) {
                    findings.add(new Finding("BAV-PE-003", "medium", String.format(Locale.ROOT,
                            "High entropy in executable section %s (%.2f bits/byte); possible packing or encryption",
                            safeName(name), entropy), entropy));
                }
            }
            verifyUnchanged(path, before, channel);
            return new Inspection(true, complete, List.copyOf(findings));
        }
    }

    private static ByteBuffer read(FileChannel channel, long offset, int length) throws IOException {
        if (offset < 0L || length < 0) throw new IOException("invalid PE read range");
        ByteBuffer buffer = ByteBuffer.allocate(length);
        long position = offset;
        while (buffer.hasRemaining()) {
            int count = channel.read(buffer, position);
            if (count < 0) throw new IOException("truncated PE structure");
            if (count == 0) continue;
            position += count;
        }
        buffer.flip();
        return buffer;
    }

    private static double entropy(FileChannel channel, long offset, long length) throws IOException {
        long[] counts = new long[256];
        ByteBuffer buffer = ByteBuffer.allocate(64 * 1024);
        long remaining = length;
        long position = offset;
        while (remaining > 0L) {
            buffer.clear();
            buffer.limit((int) Math.min(buffer.capacity(), remaining));
            int read = channel.read(buffer, position);
            if (read < 0) throw new IOException("truncated PE section during entropy inspection");
            if (read == 0) continue;
            for (int i = 0; i < read; i++) counts[Byte.toUnsignedInt(buffer.get(i))]++;
            position += read;
            remaining -= read;
        }
        double result = 0.0;
        for (long count : counts) {
            if (count == 0L) continue;
            double probability = (double) count / (double) length;
            result -= probability * (Math.log(probability) / Math.log(2.0));
        }
        return result;
    }

    private static String sectionName(byte[] bytes) {
        int length = 0;
        while (length < bytes.length && bytes[length] != 0) length++;
        return new String(bytes, 0, length, StandardCharsets.US_ASCII).trim();
    }

    private static boolean isKnownPackerSection(String name) {
        String normalized = name.toLowerCase(Locale.ROOT);
        return normalized.startsWith(".upx") || normalized.equals("upx0") || normalized.equals("upx1")
                || normalized.startsWith(".aspack") || normalized.startsWith(".themida")
                || normalized.startsWith(".vmp") || normalized.startsWith(".packed");
    }

    private static String safeName(String name) {
        return name.isBlank() ? "<unnamed>" : name.replaceAll("[^A-Za-z0-9._-]", "_");
    }

    private static void verifyUnchanged(Path path, BasicFileAttributes before, FileChannel channel) throws IOException {
        BasicFileAttributes after = Files.readAttributes(path, BasicFileAttributes.class, LinkOption.NOFOLLOW_LINKS);
        if (after.isSymbolicLink() || !after.isRegularFile() || after.size() != before.size()
                || !after.lastModifiedTime().equals(before.lastModifiedTime())
                || (before.fileKey() != null && !before.fileKey().equals(after.fileKey()))
                || channel.size() != before.size()) {
            throw new IOException("file changed while PE inspection was in progress");
        }
    }

    static void selfTest(Path directory) throws IOException {
        Path plain = directory.resolve("pe-inspector-plain.bin");
        Files.write(plain, new byte[256]);
        Inspection nonPe = inspect(plain);
        if (nonPe.peImage() || !nonPe.findings().isEmpty()) throw new AssertionError("non-PE input was misclassified");

        Path malformed = directory.resolve("pe-inspector-malformed.exe");
        byte[] bad = new byte[128];
        bad[0] = 'M'; bad[1] = 'Z';
        ByteBuffer.wrap(bad).order(ByteOrder.LITTLE_ENDIAN).putInt(0x3c, Integer.MAX_VALUE);
        Files.write(malformed, bad);
        Inspection invalid = inspect(malformed);
        if (!invalid.peImage() || invalid.findings().stream().noneMatch(f -> f.ruleId().equals("BAV-PE-001"))) {
            throw new AssertionError("malformed PE header was not reported");
        }

        Path packed = directory.resolve("pe-inspector-packed.exe");
        Files.write(packed, minimalPeWithHighEntropySection());
        Inspection result = inspect(packed);
        if (!result.peImage() || result.findings().stream().noneMatch(f -> f.ruleId().equals("BAV-PE-003"))) {
            throw new AssertionError("high-entropy executable section was not reported");
        }

        Path overBudget = directory.resolve("pe-inspector-over-budget.exe");
        byte[] header = minimalPeHeader((int) MAX_SECTION_SAMPLE_BYTES + 1, 0x200);
        try (java.io.RandomAccessFile file = new java.io.RandomAccessFile(overBudget.toFile(), "rw")) {
            file.setLength(0x200L + MAX_SECTION_SAMPLE_BYTES + 1L);
            file.seek(0L);
            file.write(header);
        }
        Inspection incomplete = inspect(overBudget);
        if (!incomplete.peImage() || incomplete.complete()) {
            throw new AssertionError("PE resource-budget exhaustion was not marked incomplete");
        }
    }

    private static byte[] minimalPeHeader(int rawSize, int rawOffset) {
        byte[] image = new byte[rawOffset];
        ByteBuffer buffer = ByteBuffer.wrap(image).order(ByteOrder.LITTLE_ENDIAN);
        image[0] = 'M'; image[1] = 'Z';
        buffer.putInt(0x3c, 0x80);
        image[0x80] = 'P'; image[0x81] = 'E';
        int coff = 0x84;
        buffer.putShort(coff + 2, (short) 1);
        buffer.putShort(coff + 16, (short) 0xF0);
        int optional = coff + COFF_HEADER_BYTES;
        buffer.putShort(optional, (short) 0x20b);
        int section = optional + 0xF0;
        byte[] name = ".text".getBytes(StandardCharsets.US_ASCII);
        System.arraycopy(name, 0, image, section, name.length);
        buffer.putInt(section + 16, rawSize);
        buffer.putInt(section + 20, rawOffset);
        buffer.putInt(section + 36, IMAGE_SCN_MEM_EXECUTE | 0x20);
        return image;
    }

    private static byte[] minimalPeWithHighEntropySection() {
        int rawOffset = 0x200;
        int rawSize = 0x10000;
        byte[] image = new byte[rawOffset + rawSize];
        ByteBuffer buffer = ByteBuffer.wrap(image).order(ByteOrder.LITTLE_ENDIAN);
        image[0] = 'M'; image[1] = 'Z';
        buffer.putInt(0x3c, 0x80);
        image[0x80] = 'P'; image[0x81] = 'E';
        int coff = 0x84;
        buffer.putShort(coff + 2, (short) 1);
        buffer.putShort(coff + 16, (short) 0xF0);
        int optional = coff + COFF_HEADER_BYTES;
        buffer.putShort(optional, (short) 0x20b);
        int section = optional + 0xF0;
        byte[] name = ".text".getBytes(StandardCharsets.US_ASCII);
        System.arraycopy(name, 0, image, section, name.length);
        buffer.putInt(section + 16, rawSize);
        buffer.putInt(section + 20, rawOffset);
        buffer.putInt(section + 36, IMAGE_SCN_MEM_EXECUTE | 0x20);
        // Deterministic high-entropy fixture; it is data, not executable code.
        int state = 0x13579bdf;
        for (int i = 0; i < rawSize; i++) {
            state ^= state << 13;
            state ^= state >>> 17;
            state ^= state << 5;
            image[rawOffset + i] = (byte) state;
        }
        return image;
    }
}
