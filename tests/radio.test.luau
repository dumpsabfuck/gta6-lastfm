-- What the mod hears on the radio.
local T = require("vise_test")
local Radio = require("radio")
local Settings = require("settings")

local PLAYER, CAR, NO_CAR = 1, 7, 0
local STATION, MOD_STATION = vise.joaat("radio_v_rock"), 0xF60CF1EA
local TITLE, ARTIST = 0xE2222222, 0x33333333

local game_time = 0

local function read(): any
    game_time += 1000
    T.fake("MISC::GET_GAME_TIMER", "i32", game_time)
    return Radio.read()
end

local function tune(car: number, station: number, title: number): any
    T.fake("PED::GET_VEHICLE_PED_IS_USING", "h", car)
    T.fake("AUDIO::_GET_PLAYER_RADIO_STATION_HASH", "u32", station)
    T.fake("AUDIO::_FIND_ENTITY_RADIO_SONG_TEXT", "u32", title)
    return read()
end

T.test("in the car, it hears the song and where it is", function()
    T.fake("PLAYER::PLAYER_PED_ID", "h", PLAYER)
    T.fake("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", true)
    T.fake("AUDIO::_FIND_ENTITY_RADIO_ARTIST_TEXT", "u32", ARTIST)
    T.fake("AUDIO::_GET_CURRENT_TRACK_TIME", "f32", 12.5)
    T.fake("AUDIO::_GET_CURRENT_TRACK_DURATION", "f32", 200)

    local sample = tune(CAR, STATION, TITLE)
    T.equal(sample, { title = TITLE, artist = ARTIST, position = 12.5, length = 200, is_modded = false })
end)

T.test("with the radio off, it hears nothing", function()
    T.fake("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", false)
    T.equal(read(), Radio.SILENCE)
    T.fake("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", true)
end)

T.test("headphones go on with the station the song was on", function()
    local sample = tune(NO_CAR, 0, TITLE)
    T.equal(sample.title, TITLE)
    T.equal(sample.position, 12.5)
end)

T.test("another song without a station has no position to trust", function()
    local sample = tune(NO_CAR, 0, TITLE + 1)
    T.equal(sample.title, TITLE + 1)
    T.equal(sample.position, -1)
end)

T.test("when the player has no station, their body may", function()
    T.fake("AUDIO::_GET_ENTITY_RADIO_STATION", "u32", MOD_STATION)
    T.equal(tune(NO_CAR, 0xFFFFFFFF, TITLE + 1), Radio.SILENCE)
    T.fake("AUDIO::_GET_ENTITY_RADIO_STATION", "u32", 0)
end)

T.test("stations of other mods only count when the player asks", function()
    T.equal(tune(CAR, MOD_STATION, TITLE), Radio.SILENCE)

    Settings.toggle("include_mods")
    local sample = read()
    T.equal(sample.title, TITLE)
    T.equal(sample.is_modded, true)
    T.equal(sample.position, -1)
end)

T.test("a talk show is silence", function()
    T.equal(tune(CAR, STATION, 0), Radio.SILENCE)
end)

T.test("paused, it hears nothing", function()
    T.equal(Radio.read(), nil)
end)
