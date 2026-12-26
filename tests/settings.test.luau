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

local function check_sources(car_radio: boolean, headphones: boolean, world_radios: boolean)
    T.equal(Settings.get("car_radio"), car_radio)
    T.equal(Settings.get("headphones"), headphones)
    T.equal(Settings.get("world_radios"), world_radios)
end

T.test("everything the player hears counts until they turn it off", function()
    forget()
    check_sources(true, true, true)
    T.equal(Settings.get("include_mods"), false)
end)

T.test("scrobbling turned off in version 1.0.0 stays off", function()
    forget()
    vise.storage.set("scrobble", false)
    check_sources(false, false, false)

    Settings.toggle("headphones")
    check_sources(false, true, false)
    T.equal(Settings.get("announce_songs"), true) -- it had no switch for the alerts
    forget()
end)

T.test("each alert has a switch of its own, on until the player turns it off", function()
    T.equal(Settings.get("announce_songs"), true)
    T.equal(Settings.get("notify"), true)
    Settings.toggle("announce_songs")
    T.equal(Settings.get("announce_songs"), false)
    T.equal(Settings.get("notify"), true)
    Settings.toggle("announce_songs")
end)
