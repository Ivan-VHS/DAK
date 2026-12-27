-- @description Kora REAPER compatibility entry point
-- @version 1.1
-- The canonical implementation is maintained in the nested kora/ directory.

local r = reaper
if not r then return end

local source_info = debug.getinfo(1, "S")
local source_path = source_info and source_info.source or ""
if source_path:sub(1, 1) == "@" then
    source_path = source_path:sub(2)
end

local script_directory = source_path:match("^(.*[\\/])")
if not script_directory then
    r.ShowMessageBox("Could not resolve this ReaScript's directory.", "Kora", 0)
    return
end

local separator = package.config:sub(1, 1)
local implementation_path = script_directory .. "kora" .. separator .. "Kora_Prefix_Selected_Tracks.lua"
local implementation, load_error = loadfile(implementation_path)
if not implementation then
    r.ShowMessageBox(
        "Could not load the canonical Kora script:\n" .. implementation_path .. "\n\n" .. tostring(load_error),
        "Kora",
        0
    )
    return
end

implementation()
