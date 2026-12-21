-- The player's choices, which VISE keeps on disk.

export type Name = "scrobble" | "notify" | "include_mods"

local DEFAULTS: { [string]: boolean } = {
    scrobble = true,
    notify = true,
    include_mods = false,
}

local Settings = {}

function Settings.get(name: Name): boolean
    local saved = vise.storage.get(name)
    return if type(saved) == "boolean" then saved else DEFAULTS[name]
end

function Settings.toggle(name: Name)
    vise.storage.set(name, not Settings.get(name))
end

return Settings
