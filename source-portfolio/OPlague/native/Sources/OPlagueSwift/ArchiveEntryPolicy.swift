import OPlagueCore

public struct ArchiveLimits: Sendable, Equatable {
    public let maxEntries: UInt32
    public let maxEntryBytes: UInt64
    public let maxTotalBytes: UInt64

    public init(maxEntries: UInt32, maxEntryBytes: UInt64, maxTotalBytes: UInt64) {
        self.maxEntries = maxEntries
        self.maxEntryBytes = maxEntryBytes
        self.maxTotalBytes = maxTotalBytes
    }
}

public enum ArchiveEntryViolation: Error, Equatable {
    case invalidArguments
    case pathLength
    case absolutePath
    case traversalOrEmptyComponent
    case unsupportedPathByte
    case entryCountExceeded
    case entryTooLarge
    case totalSizeExceeded
    case unknownStatus(Int32)
}

/// Read-only preflight for archive metadata. It never extracts or executes entries.
public enum ArchiveEntryPolicy {
    public static func validate(
        path: String,
        uncompressedBytes: UInt64,
        priorTotalBytes: UInt64,
        entryIndex: UInt32,
        limits: ArchiveLimits
    ) throws {
        let bytes = Array(path.utf8)
        let status = bytes.withUnsafeBufferPointer { buffer in
            oplague_archive_entry_check(
                buffer.baseAddress.map { UnsafeRawPointer($0).assumingMemoryBound(to: CChar.self) },
                buffer.count,
                uncompressedBytes,
                priorTotalBytes,
                limits.maxEntryBytes,
                limits.maxTotalBytes,
                entryIndex,
                limits.maxEntries
            )
        }

        switch status {
        case 0: return
        case 1: throw ArchiveEntryViolation.invalidArguments
        case 2: throw ArchiveEntryViolation.pathLength
        case 3: throw ArchiveEntryViolation.absolutePath
        case 4: throw ArchiveEntryViolation.traversalOrEmptyComponent
        case 5: throw ArchiveEntryViolation.unsupportedPathByte
        case 6: throw ArchiveEntryViolation.entryCountExceeded
        case 7: throw ArchiveEntryViolation.entryTooLarge
        case 8: throw ArchiveEntryViolation.totalSizeExceeded
        default: throw ArchiveEntryViolation.unknownStatus(status)
        }
    }
}