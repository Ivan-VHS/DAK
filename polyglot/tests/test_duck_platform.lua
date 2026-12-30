local source = arg[1]
if source == nil then error("pass the Duck Lua adapter source directory") end
package.path = source .. "/?.lua;" .. package.path
local duck = require("duck_platform")

local ok, reason = duck.validate_module({
    abi_version = 2,
    module_id = "duck.mora.shell",
    module_version = "2.0.0",
    required_capabilities = "0000000000000001",
    optional_capabilities = "0000000000000006"
})
assert(ok, reason)

local overlap_ok, overlap_reason = duck.validate_module({
    abi_version = 2,
    module_id = "duck.storage.vfs",
    module_version = "1.0.0",
    required_capabilities = "0000000000000003",
    optional_capabilities = "0000000000000002"
})
assert(not overlap_ok and overlap_reason == "capability-overlap")

local mask_ok, mask_reason = duck.validate_module({
    abi_version = 2,
    module_id = "duck.storage.vfs",
    module_version = "1.0.0",
    required_capabilities = 1,
    optional_capabilities = "0000000000000000"
})
assert(not mask_ok and mask_reason == "invalid-capability-mask")

print("Duck Lua adapter validation passed.")
