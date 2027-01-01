const std = @import("std");

export fn ivhs_duck_zig_abi_version() callconv(.c) u32 {
    return 1;
}

/// Validates a half-open physical address extent without overflowing.
/// Status: 0 valid, 1 empty extent, 2 outside the configured physical limit.
export fn ivhs_duck_validate_physical_range(
    base: u64,
    length: u64,
    physical_limit: u64,
) callconv(.c) u8 {
    if (length == 0) return 1;
    if (base > physical_limit) return 2;
    if (length > physical_limit - base) return 2;
    return 0;
}

test "physical range accepts a valid half-open extent" {
    try std.testing.expectEqual(@as(u8, 0), ivhs_duck_validate_physical_range(0x1000, 0x2000, 0x10000));
}

test "physical range rejects empty and overflowing extents" {
    try std.testing.expectEqual(@as(u8, 1), ivhs_duck_validate_physical_range(0x1000, 0, 0x10000));
    try std.testing.expectEqual(@as(u8, 2), ivhs_duck_validate_physical_range(0xF000, 0x2000, 0x10000));
    try std.testing.expectEqual(@as(u8, 2), ivhs_duck_validate_physical_range(0x10001, 1, 0x10000));
}
