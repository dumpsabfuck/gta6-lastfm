-- The player's choices.
local T = require("vise_test")
local Settings = require("settings")

local SOURCES = { "car_radio", "headphones", "world_radios" }

local function forget()
    for _, name in SOURCES do
        vise.storage.set(name, nil)
    end
    vise.storage.set("scrobble", nil)
end

T.test("everything the player hears counts until they turn it off", function()
    forget()
    for _, name in SOURCES do
        T.equal(Settings.get(name), true)
    end
    T.equal(Settings.get("include_mods"), false)
end)

T.test("scrobbling turned off in version 1.0.0 stays off", function()
    forget()
    vise.storage.set("scrobble", false)
    T.equal(Settings.hears_nothing(), true)

    Settings.toggle("headphones")
    T.equal(Settings.get("headphones"), true)
    T.equal(Settings.get("car_radio"), false)
    T.equal(Settings.hears_nothing(), false)
    forget()
end)
