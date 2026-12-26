-- Wire-level validator for Duck user-space module manifests.
-- This does not load code and does not grant kernel capabilities.
local M = {}
M.ABI_VERSION = 2
M.MAX_MODULE_ID_BYTES = 128
M.MAX_VERSION_BYTES = 64

local function valid_id(value)
    return type(value) == "string"
        and #value >= 1 and #value <= M.MAX_MODULE_ID_BYTES
        and value:match("^[A-Za-z0-9][A-Za-z0-9._%-]*$") ~= nil
end

local function hex_value(ch)
    local byte = string.byte(ch)
    if byte >= 48 and byte <= 57 then return byte - 48 end
    if byte >= 65 and byte <= 70 then return byte - 55 end
    if byte >= 97 and byte <= 102 then return byte - 87 end
    return nil
end

local function valid_mask(value)
    return type(value) == "string" and #value == 16
        and value:match("^[A-Fa-f0-9]+$") ~= nil
end

local function masks_overlap(left, right)
    for index = 1, 16 do
        local a = hex_value(string.sub(left, index, index))
        local b = hex_value(string.sub(right, index, index))
        for _ = 1, 4 do
            if a % 2 == 1 and b % 2 == 1 then return true end
            a = math.floor(a / 2)
            b = math.floor(b / 2)
        end
    end
    return false
end

local function valid_version(value)
    return type(value) == "string"
        and #value >= 1 and #value <= M.MAX_VERSION_BYTES
        and value:match("^[A-Za-z0-9][A-Za-z0-9.+%-]*$") ~= nil
end

function M.validate_module(module)
    if type(module) ~= "table" then return false, "module-not-table" end
    if module.abi_version ~= M.ABI_VERSION then return false, "abi-mismatch" end
    if not valid_id(module.module_id) then return false, "invalid-module-id" end
    if not valid_version(module.module_version) then return false, "invalid-module-version" end
    local required = module.required_capabilities or "0000000000000000"
    local optional = module.optional_capabilities or "0000000000000000"
    if not valid_mask(required) or not valid_mask(optional) then
        return false, "invalid-capability-mask"
    end
    if masks_overlap(required, optional) then
        return false, "capability-overlap"
    end
    return true, "ok"
end

return M
