-- Sandboxed GUI scripting API for Duck/Mora.
-- Scripts get semantic actions, never filesystem, shell, network or process APIs.
local M = {}

local function readonly(source)
    return setmetatable({}, {
        __index = source,
        __newindex = function()
            error("read-only library", 2)
        end,
        __metatable = false,
    })
end

local function valid_id(value)
    return type(value) == "string"
        and #value > 0
        and #value <= 96
        and value:match("^[%w_.:%-]+$") ~= nil
end

local function contains(grants, capability)
    return grants[capability] == true
end

local function with_budget(runtime, callback, ...)
    if runtime.closed then
        return false, "runtime-closed"
    end
    local spent = 0
    local quantum = runtime.instruction_quantum
    local limit = runtime.instruction_limit
    local old_hook, old_mask, old_count = debug.gethook()
    debug.sethook(function()
        spent = spent + quantum
        if spent > limit then
            error("instruction-budget-exceeded", 0)
        end
    end, "", quantum)
    local result = table.pack(pcall(callback, ...))
    debug.sethook(old_hook, old_mask, old_count)
    if not result[1] then
        return false, tostring(result[2])
    end
    return true, table.unpack(result, 2, result.n)
end

function M.new(host, grants, options)
    assert(type(host) == "table", "host adapter is required")
    assert(type(host.invoke) == "function", "host.invoke is required")
    assert(type(grants) == "table", "grants table is required")
    options = options or {}

    local runtime = {
        host = host,
        grants = grants,
        actions = {},
        closed = false,
        max_actions = options.max_actions or 32,
        max_source_bytes = options.max_source_bytes or 32768,
        max_payload_bytes = options.max_payload_bytes or 4096,
        instruction_limit = options.instruction_limit or 100000,
        instruction_quantum = options.instruction_quantum or 1000,
    }
    assert(runtime.max_actions >= 1 and runtime.max_actions <= 128, "invalid action limit")
    assert(runtime.max_source_bytes >= 1 and runtime.max_source_bytes <= 65536, "invalid source limit")
    assert(runtime.max_payload_bytes >= 1 and runtime.max_payload_bytes <= 16384, "invalid payload limit")
    assert(runtime.instruction_limit >= 1000 and runtime.instruction_limit <= 10000000, "invalid instruction limit")
    assert(runtime.instruction_quantum >= 100 and runtime.instruction_quantum <= 10000, "invalid instruction quantum")

    local ui = {}

    function ui.on(action_id, callback)
        if not contains(runtime.grants, "ui.register") then
            error("capability-denied:ui.register", 2)
        end
        if not valid_id(action_id) or type(callback) ~= "function" then
            error("invalid-action-registration", 2)
        end
        if runtime.actions[action_id] ~= nil then
            error("duplicate-action-id", 2)
        end
        local count = 0
        for _ in pairs(runtime.actions) do count = count + 1 end
        if count >= runtime.max_actions then
            error("action-limit-exceeded", 2)
        end
        runtime.actions[action_id] = callback
        return true
    end

    function ui.invoke(operation, payload)
        if not valid_id(operation) then
            error("invalid-operation-id", 2)
        end
        if not contains(runtime.grants, "operation:" .. operation) then
            error("capability-denied:operation:" .. operation, 2)
        end
        if type(payload) ~= "table" and type(payload) ~= "string"
            and type(payload) ~= "number" and type(payload) ~= "boolean"
            and payload ~= nil then
            error("unsupported-payload-type", 2)
        end
        if type(payload) == "string" and #payload > runtime.max_payload_bytes then
            error("payload-limit-exceeded", 2)
        end
        return runtime.host.invoke(operation, payload)
    end

    function ui.notify(message)
        if not contains(runtime.grants, "ui.notify") then
            error("capability-denied:ui.notify", 2)
        end
        if type(message) ~= "string" or #message > runtime.max_payload_bytes then
            error("invalid-notification", 2)
        end
        if type(runtime.host.notify) ~= "function" then
            return false, "notification-service-unavailable"
        end
        return runtime.host.notify(message)
    end

    local safe_math = {}
    for key, value in pairs(math) do
        if type(value) == "function" or type(value) == "number" then
            safe_math[key] = value
        end
    end

    local safe_string = {
        byte = string.byte,
        char = string.char,
        find = string.find,
        format = string.format,
        len = string.len,
        lower = string.lower,
        match = string.match,
        rep = string.rep,
        sub = string.sub,
        upper = string.upper,
    }
    local safe_table = {
        concat = table.concat,
        insert = table.insert,
        remove = table.remove,
        sort = table.sort,
    }

    runtime.environment = {
        assert = assert,
        error = error,
        ipairs = ipairs,
        pairs = pairs,
        next = next,
        pcall = pcall,
        select = select,
        tonumber = tonumber,
        tostring = tostring,
        type = type,
        math = readonly(safe_math),
        string = readonly(safe_string),
        table = readonly(safe_table),
        ui = readonly(ui),
    }
    setmetatable(runtime.environment, {
        __index = function(_, key)
            error("global-not-available:" .. tostring(key), 2)
        end,
        __newindex = function(_, key)
            error("global-write-denied:" .. tostring(key), 2)
        end,
        __metatable = false,
    })
    return runtime
end

function M.load(runtime, source, chunk_name)
    if type(runtime) ~= "table" or runtime.closed then
        return false, "runtime-closed"
    end
    if type(source) ~= "string" or #source > runtime.max_source_bytes then
        return false, "source-limit-exceeded"
    end
    local chunk, compile_error = load(source, chunk_name or "duck-gui-script", "t",
        runtime.environment)
    if chunk == nil then
        return false, tostring(compile_error)
    end
    return with_budget(runtime, chunk)
end

function M.dispatch(runtime, action_id, payload)
    if type(runtime) ~= "table" or runtime.closed then
        return false, "runtime-closed"
    end
    if not valid_id(action_id) then
        return false, "invalid-action-id"
    end
    local callback = runtime.actions[action_id]
    if callback == nil then
        return false, "action-not-registered"
    end
    return with_budget(runtime, callback, payload)
end

function M.close(runtime)
    if type(runtime) ~= "table" then
        return false
    end
    runtime.closed = true
    runtime.actions = {}
    runtime.environment = {}
    return true
end

return M
