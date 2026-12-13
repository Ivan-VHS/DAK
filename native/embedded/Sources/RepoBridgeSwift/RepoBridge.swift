import RepoBridgeC

/// Host-side validation for memory-map and boot metadata. It does not access physical memory.
public enum DuckKernelBridge {
    public static func isValidMemoryRange(base: UInt64, length: UInt64, limit: UInt64, pageSize: UInt64) -> Bool {
        duck_memory_range_valid(base, length, limit, pageSize) != 0
    }

    public static func isValidBootArgument(_ argument: String) -> Bool {
        argument.withCString { duck_boot_argument_valid($0, argument.utf8.count + 1) != 0 }
    }
}
