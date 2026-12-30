local gui = dofile("lua/duck/gui.lua")

local invoked = {}
local notified = nil
local host = {
    invoke = function(operation, payload)
        invoked[#invoked + 1] = { operation, payload }
        return true
    end,
    notify = function(message)
        notified = message
        return true
    end,
}

local runtime = gui.new(host, {
    ["ui.register"] = true,
    ["ui.notify"] = true,
    ["operation:settings.save"] = true,
}, {
    instruction_limit = 10000,
    instruction_quantum = 100,
})

local loaded, result = gui.load(runtime, [[
    ui.on("save", function(payload)
        ui.invoke("settings.save", payload)
        ui.notify("Saved")
    end)
]])
assert(loaded, tostring(result))
local dispatched, dispatch_result = gui.dispatch(runtime, "save", { value = "Duck" })
assert(dispatched, tostring(dispatch_result))
assert(#invoked == 1 and invoked[1][1] == "settings.save")
assert(notified == "Saved")

local denied, denied_reason = gui.load(runtime, [[
    ui.invoke("system.shutdown", {})
]])
assert(not denied and denied_reason:find("capability%-denied"))

local forbidden, forbidden_reason = gui.load(runtime, [[
    return os.execute("echo forbidden")
]])
assert(not forbidden and forbidden_reason:find("global%-not%-available"))

local runaway, runaway_reason = gui.load(runtime, [[
    while true do end
]])
assert(not runaway and runaway_reason:find("instruction%-budget%-exceeded"))

assert(gui.close(runtime))
local after_close, close_reason = gui.dispatch(runtime, "save", {})
assert(not after_close and close_reason == "runtime-closed")

print("Duck Lua GUI scripting contracts: PASS")
