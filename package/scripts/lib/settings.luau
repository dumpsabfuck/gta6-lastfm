-- The player's choices, which VISE keeps on disk.

export type Name = "car_radio" | "headphones" | "world_radios" | "include_mods" | "notify"

local DEFAULTS: { [string]: boolean } = {
    car_radio = true,
    headphones = true,
    world_radios = true,
    include_mods = false,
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

function Settings.hears_nothing(): boolean
    return not (Settings.get("car_radio") or Settings.get("headphones") or Settings.get("world_radios"))
end

return Settings
