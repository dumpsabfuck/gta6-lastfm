-- The player's choices, which VISE keeps on disk.

export type Name = "car_radio" | "headphones" | "world_radios" | "include_mods" | "announce_songs" | "notify"

-- Which of the world's radios count: every one, only the ones the player hears well, or only the ones beside them.
export type WorldLevel = "all" | "near" | "beside"

local DEFAULTS: { [string]: boolean } = {
    car_radio = true,
    headphones = true,
    world_radios = true,
    include_mods = false,
    announce_songs = true,
    notify = true,
}

-- Version 1.0.0 had a single switch for all of these, and whoever turned it off still wants them off.
local WAS_SCROBBLE = { car_radio = true, headphones = true, world_radios = true }

local Settings = {}

function Settings.get(name: Name): boolean
    local saved = vise.storage.get(name)
    if saved == nil and WAS_SCROBBLE[name] then
        saved = vise.storage.get("scrobble")
    end
    return if type(saved) == "boolean" then saved else DEFAULTS[name]
end

function Settings.toggle(name: Name)
    vise.storage.set(name, not Settings.get(name))
end

function Settings.world_level(): WorldLevel
    local saved = vise.storage.get("world_level")
    return if saved == "near" or saved == "beside" then saved else "all"
end

function Settings.set_world_level(level: WorldLevel)
    vise.storage.set("world_level", level)
end

return Settings
