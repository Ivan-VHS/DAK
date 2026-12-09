package ai.duckos.beelzebub;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.Locale;
import java.util.Set;
import java.util.zip.ZipEntry;
import java.util.zip.ZipException;
import java.util.zip.ZipInputStream;

final class AdvancedProbes {
    private static final byte[] EICAR =
            "X5O!P%@AP[4\\PZX54(P^)7CC)7}$EICAR-STANDARD-ANTIVIRUS-TEST-FILE!$H+H*"
                    .getBytes(StandardCharsets.US_ASCII);
    private static final int MAX_ARCHIVE_ENTRIES = 4096;
    private static final long MAX_ARCHIVE_TOTAL_BYTES = 64L * 1024L * 1024L;
    private static final long MAX_ARCHIVE_ENTRY_BYTES = 8L * 1024L * 1024L;
    private static final int MAX_SAMPLE_BYTES = 2 * 1024 * 1024;
    private static final int ENTROPY_SAMPLE_BYTES = 256 * 1024;
    private static final double PACKED_ENTROPY_THRESHOLD = 7.55;
    private static final Set<String> SCRIPT_EXTENSIONS = Set.of(
            "ps1", "psm1", "vbs", "vbe", "js", "jse", "hta", "bat",
            "cmd", "sh", "py", "wsf", "wsh"
    );
    private static final String[] SCRIPT_TOKENS = {
            "downloadstring", "frombase64string", "invoke-expression", "iex(",
            "certutil -urlcache", "bitsadmin /transfer", "-windowstyle hidden",
            "powershell -enc", "encodedcommand", "/dev/tcp/", "curl | sh", "wget | sh"
    };

    record Detection(String ruleId, String name, String severity, String reason) {}

    private AdvancedProbes() {}

    static boolean isZipHeader(byte[] prefix, int length) {
        return length >= 4 && prefix[0] == 'P' && prefix[1] == 'K' &&
                ((prefix[2] == 3 && prefix[3] == 4) ||
                 (prefix[2] == 5 && prefix[3] == 6) ||
                 (prefix[2] == 7 && prefix[3] == 8));
    }

    static Detection inspectScript(String filename, byte[] sample) {
        String extension = extension(filename);
        if (!SCRIPT_EXTENSIONS.contains(extension)) {
            return null;
        }
        String text = new String(sample, StandardCharsets.ISO_8859_1)
                .toLowerCase(Locale.ROOT);
        int matches = 0;
        String last = "";
        for (String token : SCRIPT_TOKENS) {
            if (text.contains(token)) {
                ++matches;
                last = token;
            }
        }
        if (matches < 2) {
            return null;
        }
        return new Detection(
                "BAV-E-101",
                "Suspicious script pattern",
                "SUSPICIOUS",
                "Several risky script markers were found; matched marker: " + last
        );
    }

    static Detection inspectPe(byte[] sample, long fileSize) {
        if (sample.length < 2 || sample[0] != 'M' || sample[1] != 'Z') {
            return null;
        }
        if (sample.length < 64) {
            return malformedPe("DOS header is truncated");
        }

        long peOffsetLong = readU32(sample, 0x3c);
        if (peOffsetLong < 64L || peOffsetLong > sample.length - 24L) {
            return malformedPe("PE header offset is outside the inspected header window");
        }
        int peOffset = (int) peOffsetLong;
        if (sample[peOffset] != 'P' || sample[peOffset + 1] != 'E' ||
                sample[peOffset + 2] != 0 || sample[peOffset + 3] != 0) {
            return malformedPe("PE signature is missing");
        }

        int sectionCount = readU16(sample, peOffset + 6);
        int optionalSize = readU16(sample, peOffset + 20);
        int optionalOffset = peOffset + 24;
        if (sectionCount < 1 || sectionCount > 96) {
            return malformedPe("section count is outside the supported range");
        }
        if (optionalSize < 2 || (long) optionalOffset + optionalSize > sample.length) {
            return malformedPe("optional header is truncated");
        }
        int optionalMagic = readU16(sample, optionalOffset);
        if (optionalMagic != 0x10b && optionalMagic != 0x20b) {
            return malformedPe("optional header has an unsupported PE32/PE32+ magic");
        }

        long sectionTableLong = (long) optionalOffset + optionalSize;
        long sectionTableEnd = sectionTableLong + (long) sectionCount * 40L;
        if (sectionTableLong > Integer.MAX_VALUE || sectionTableEnd > sample.length) {
            return malformedPe("section table is truncated");
        }
        int sectionTable = (int) sectionTableLong;
        for (int index = 0; index < sectionCount; ++index) {
            int base = sectionTable + index * 40;
            String name = sectionName(sample, base);
            long virtualSize = readU32(sample, base + 8);
            long rawSize = readU32(sample, base + 16);
            long characteristics = readU32(sample, base + 36);
            boolean executable = (characteristics & 0x20000000L) != 0L;
            boolean writable = (characteristics & 0x80000000L) != 0L;

            if (executable && writable) {
                return new Detection(
                        "BAV-E-201", "Writable executable PE section", "SUSPICIOUS",
                        "PE section '" + name + "' is simultaneously writable and executable"
                );
            }
            if (executable && rawSize == 0L && virtualSize > 1024L * 1024L) {
                return new Detection(
                        "BAV-E-202", "Virtual-only executable PE section", "SUSPICIOUS",
                        "PE section '" + name + "' is executable, has no raw bytes, and reserves over 1 MiB"
                );
            }
            if (isKnownPackerSection(name)) {
                return new Detection(
                        "BAV-E-203", "Known packer section marker", "SUSPICIOUS",
                        "PE section name '" + name + "' is commonly associated with executable packers"
                );
            }
        }

        if (fileSize > 65536L && shannonEntropy(sample) >= PACKED_ENTROPY_THRESHOLD) {
            return new Detection(
                    "BAV-E-204", "High-entropy PE sample", "SUSPICIOUS",
                    String.format(Locale.ROOT, "PE sample entropy is %.2f bits per byte", shannonEntropy(sample))
            );
        }
        return null;
    }

    static Detection scanArchive(ZipInputStream archive, SignatureCatalog signatures)
            throws IOException {
        long totalUnpacked = 0L;
        int entries = 0;
        Detection nestedArchive = null;
        try {
            ZipEntry entry;
            while ((entry = archive.getNextEntry()) != null) {
                ++entries;
                if (entries > MAX_ARCHIVE_ENTRIES) {
                    return archiveLimit("archive entry count exceeded " + MAX_ARCHIVE_ENTRIES);
                }
                if (entry.isDirectory()) {
                    continue;
                }

                String entryName = entry.getName() == null ? "" : entry.getName();
                if (!isSafeEntryName(entryName)) {
                    return new Detection(
                            "BAV-E-301", "Unsafe archive entry path", "SUSPICIOUS",
                            "ZIP entry path is absolute or contains a parent-directory component: " +
                                    printableEntryName(entryName)
                    );
                }
                if (entry.getSize() > MAX_ARCHIVE_ENTRY_BYTES) {
                    return archiveLimit("ZIP entry declares more than the 8 MiB per-entry scan limit");
                }

                MessageDigest digest = newSha256();
                byte[] buffer = new byte[65536];
                byte[] tail = new byte[EICAR.length - 1];
                int tailLength = 0;
                long entryBytes = 0L;
                ByteArrayOutputStream sample = new ByteArrayOutputStream(65536);
                boolean eicar = false;

                int read;
                while ((read = archive.read(buffer)) != -1) {
                    if (read == 0) {
                        continue;
                    }
                    entryBytes += read;
                    totalUnpacked += read;
                    if (entryBytes > MAX_ARCHIVE_ENTRY_BYTES ||
                            totalUnpacked > MAX_ARCHIVE_TOTAL_BYTES) {
                        return archiveLimit("ZIP expanded data exceeded the bounded scan budget");
                    }
                    digest.update(buffer, 0, read);
                    if (!eicar) {
                        byte[] combined = new byte[tailLength + read];
                        System.arraycopy(tail, 0, combined, 0, tailLength);
                        System.arraycopy(buffer, 0, combined, tailLength, read);
                        eicar = contains(combined, EICAR);
                        tailLength = Math.min(tail.length, combined.length);
                        System.arraycopy(combined, combined.length - tailLength, tail, 0, tailLength);
                    }
                    if (sample.size() < MAX_SAMPLE_BYTES) {
                        sample.write(buffer, 0, Math.min(read, MAX_SAMPLE_BYTES - sample.size()));
                    }
                }

                String memberHash = hex(digest.digest());
                if (eicar) {
                    return new Detection(
                            "BAV-E-001", "EICAR test file", "HIGH",
                            "Standard EICAR test content was found in ZIP member '" +
                                    printableEntryName(entryName) + "' (member SHA-256 " + memberHash + ")"
                    );
                }
                SignatureCatalog.Indicator known = signatures.find(memberHash);
                if (known != null) {
                    return new Detection(
                            "BAV-E-010", known.label(), known.severity(),
                            "Local SHA-256 indicator matched ZIP member '" +
                                    printableEntryName(entryName) + "'"
                    );
                }

                byte[] sampled = sample.toByteArray();
                Detection script = inspectScript(entryName, sampled);
                if (script != null) {
                    return new Detection(
                            script.ruleId(), script.name(), script.severity(),
                            script.reason() + " in ZIP member '" + printableEntryName(entryName) + "'"
                    );
                }
                Detection pe = inspectPe(sampled, entryBytes);
                if (pe != null) {
                    return new Detection(
                            pe.ruleId(), pe.name(), pe.severity(),
                            pe.reason() + " in ZIP member '" + printableEntryName(entryName) + "'"
                    );
                }
                if (nestedArchive == null && isZipHeader(sampled, sampled.length) &&
                        extension(entryName).equals("zip")) {
                    nestedArchive = new Detection(
                            "BAV-E-304", "Nested archive not inspected", "SUSPICIOUS",
                            "Nested ZIP member '" + printableEntryName(entryName) +
                                    "' was not expanded; inspect it separately"
                    );
                }
                archive.closeEntry();
            }
        } catch (ZipException malformed) {
            return new Detection(
                    "BAV-E-303", "Malformed ZIP archive", "SUSPICIOUS",
                    "ZIP structure or entry checksum could not be validated"
            );
        }
        return nestedArchive;
    }

    static byte[] readSample(InputStream input, MessageDigest digest, long maxBytes)
            throws IOException {
        ByteArrayOutputStream sample = new ByteArrayOutputStream(65536);
        byte[] buffer = new byte[65536];
        long readTotal = 0L;
        int count;
        while ((count = input.read(buffer)) != -1) {
            if (count == 0) {
                continue;
            }
            digest.update(buffer, 0, count);
            readTotal += count;
            if (sample.size() < maxBytes) {
                sample.write(buffer, 0, (int) Math.min((long) count, maxBytes - sample.size()));
            }
        }
        return sample.toByteArray();
    }

    static void drain(InputStream input) throws IOException {
        byte[] buffer = new byte[65536];
        while (input.read(buffer) != -1) {
            // Consume the compressed file tail so the raw-file digest covers all bytes.
        }
    }

    private static Detection malformedPe(String detail) {
        return new Detection("BAV-E-200", "Malformed PE image", "SUSPICIOUS", detail);
    }

    private static Detection archiveLimit(String detail) {
        return new Detection("BAV-E-302", "Archive scan limit reached", "SUSPICIOUS", detail);
    }

    private static boolean isSafeEntryName(String name) {
        if (name.isEmpty() || name.indexOf('\0') >= 0) {
            return false;
        }
        String normalized = name.replace('\\', '/');
        if (normalized.startsWith("/") || normalized.startsWith("//") ||
                (normalized.length() >= 2 && normalized.charAt(1) == ':')) {
            return false;
        }
        for (String component : normalized.split("/", -1)) {
            if (component.equals("..")) {
                return false;
            }
        }
        return true;
    }

    private static String printableEntryName(String name) {
        String safe = name.replace('\0', '?').replace('\r', '?').replace('\n', '?');
        return safe.length() <= 180 ? safe : safe.substring(0, 180) + "…";
    }

    private static boolean isKnownPackerSection(String name) {
        String lower = name.toLowerCase(Locale.ROOT);
        return lower.equals("upx0") || lower.equals("upx1") ||
                lower.startsWith(".aspack") || lower.startsWith(".themida");
    }

    private static String sectionName(byte[] data, int offset) {
        int length = 0;
        while (length < 8 && data[offset + length] != 0) {
            ++length;
        }
        return new String(data, offset, length, StandardCharsets.US_ASCII);
    }

    private static String extension(String filename) {
        int slash = Math.max(filename.lastIndexOf('/'), filename.lastIndexOf('\\'));
        int dot = filename.lastIndexOf('.');
        return dot <= slash ? "" : filename.substring(dot + 1).toLowerCase(Locale.ROOT);
    }

    private static int readU16(byte[] data, int offset) {
        return (data[offset] & 0xff) | ((data[offset + 1] & 0xff) << 8);
    }

    private static long readU32(byte[] data, int offset) {
        return ((long) data[offset] & 0xffL) |
                (((long) data[offset + 1] & 0xffL) << 8) |
                (((long) data[offset + 2] & 0xffL) << 16) |
                (((long) data[offset + 3] & 0xffL) << 24);
    }

    private static double shannonEntropy(byte[] sample) {
        int counted = Math.min(sample.length, ENTROPY_SAMPLE_BYTES);
        if (counted == 0) {
            return 0.0;
        }
        long[] frequencies = new long[256];
        for (int index = 0; index < counted; ++index) {
            ++frequencies[sample[index] & 0xff];
        }
        double entropy = 0.0;
        for (long frequency : frequencies) {
            if (frequency == 0L) {
                continue;
            }
            double probability = (double) frequency / (double) counted;
            entropy -= probability * (Math.log(probability) / Math.log(2.0));
        }
        return entropy;
    }

    private static boolean contains(byte[] data, byte[] pattern) {
        outer:
        for (int start = 0; start <= data.length - pattern.length; ++start) {
            for (int index = 0; index < pattern.length; ++index) {
                if (data[start + index] != pattern[index]) {
                    continue outer;
                }
            }
            return true;
        }
        return false;
    }

    private static MessageDigest newSha256() {
        try {
            return MessageDigest.getInstance("SHA-256");
        } catch (NoSuchAlgorithmException impossible) {
            throw new IllegalStateException("SHA-256 is unavailable", impossible);
        }
    }

    private static String hex(byte[] bytes) {
        return java.util.HexFormat.of().formatHex(bytes);
    }
}
