-- Reads the radio once a second, sends it to lastfm.asi, and shows what comes back on the radio, on the phone, on
-- the HUD and in the notices. src/plugin.cpp lists the events between the two.

local App = require("@/app")
local ArtistLine = require("@/artist_line")
local HudLine = require("@/hud_line")
local Language = require("@/language")
local Notice = require("@/notice")
local Radio = require("@/radio")

local SAMPLE_EVERY = 1 -- seconds
local MAX_FAILURES = 10 -- in a row: this version of the game may not have what we ask for

local state: any = nil -- until the plugin answers, and it won't in a version of the game it doesn't know
local since_sample = 0
local failures = 0
local started = false

vise.events.on("lastfm.state", function(new_state: any)
    state = new_state
    Notice.update(state)
    ArtistLine.update(state)
end)

local function send_sample(elapsed: number, sample: Radio.Sample)
    vise.events.emit("lastfm.sample", {
        elapsed = elapsed,
        title = sample.title,
        artist = sample.artist,
        position = sample.position,
        length = sample.length,
        is_modded = sample.is_modded,
    })
end

local function update_radio(elapsed: number)
    if not started then -- not before the first tick, or the plugin may not be listening yet
        started = true
        vise.events.emit("lastfm.refresh", {})
    end
    if Language.update() and state then
        ArtistLine.update(state)
    end

    local sample = Radio.read()
    if sample then
        send_sample(elapsed, sample)
    end
end

-- One handler for each, because VISE retires one that fails and the others go on.
vise.on_tick(function(elapsed: number)
    if state and vise.native.available() then
        App.step(elapsed, state)
        Notice.step(elapsed)
    end
end)

vise.on_tick(function(elapsed: number)
    if state and vise.native.available() and vise.gameui.available() then
        HudLine.step(elapsed, state, App.is_open())
    end
end)

vise.on_tick(function(elapsed: number)
    since_sample += elapsed
    if since_sample < SAMPLE_EVERY or failures >= MAX_FAILURES or not vise.native.available() then
        return
    end

    local ok, problem = pcall(update_radio, since_sample)
    if ok then
        failures = 0
    else
        failures += 1
        vise.log("[lastfm] can't read the radio: " .. tostring(problem))
        send_sample(since_sample, Radio.SILENCE)
    end
    since_sample = 0
end)

vise.on_unload(function()
    ArtistLine.clear()
    App.unload()
end)
