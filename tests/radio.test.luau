-- What the mod hears on the radio.
local T = require("vise_test")
local Radio = require("radio")
local Settings = require("settings")

local PLAYER, CAR, NO_CAR = 1, 7, 0
local STATION, MOD_STATION, CLUB_STATION = vise.joaat("radio_v_rock"), 0xF60CF1EA, 320766599
local TITLE, ARTIST = 0xE2222222, 0x33333333

local game_time = 0

local function hex_of(id: number): string
    return (string.gsub(T.handle(id), ".", function(byte: string)
        return string.format("%02x", string.byte(byte))
    end))
end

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

    T.equal(tune(NO_CAR, 0, TITLE).is_modded, true) -- the headphones go on with it, and so does the next song
    T.equal(tune(NO_CAR, 0, TITLE + 3).is_modded, true)
    T.equal(tune(CAR, STATION, TITLE).is_modded, false)
end)

-- On foot and without headphones, with these radios around: { title, metres away, is it on }.
local function read_among(radios: { any }, station: number?): any
    local handles, titles = {}, {}
    local places, are_on = { { 0, 0, 0 } }, { false } -- the player comes first
    for index, radio in radios do
        table.insert(handles, hex_of(100 + index))
        table.insert(places, { radio[2], 0, 0 })
        table.insert(are_on, radio[3])
        if radio[3] then
            table.insert(titles, radio[1])
        end
    end
    vise.events.emit("lastfm.world_radios", { handles = handles })
    T.wait(100)

    T.fake("ENTITY::DOES_ENTITY_EXIST", "b", true)
    T.fake("PED::GET_VEHICLE_PED_IS_USING", "h", NO_CAR)
    T.fake("AUDIO::_GET_PLAYER_RADIO_STATION_HASH", "u32", 0)
    T.fake("AUDIO::_GET_ENTITY_RADIO_STATION", "u32", station or STATION)
    T.fake_seq("ENTITY::GET_ENTITY_COORDS", "v3", places)
    T.fake_seq("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", are_on)
    T.fake_seq("AUDIO::_FIND_ENTITY_RADIO_SONG_TEXT", "u32", if #titles > 0 then titles else { 0 })
    local sample = read()
    T.unfake("ENTITY::GET_ENTITY_COORDS")
    T.unfake("AUDIO::_GET_ENTITY_RADIO_IS_ON")
    T.unfake("AUDIO::_FIND_ENTITY_RADIO_SONG_TEXT")
    T.fake("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", true)
    T.fake("AUDIO::_GET_ENTITY_RADIO_STATION", "u32", 0)
    return sample
end

T.test("on foot and without headphones, it asks for the radios around", function()
    T.fake("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", false)
    T.fake("ENTITY::GET_ENTITY_COORDS", "v3", 10, 20, 30)
    T.clear_events()
    T.equal(tune(NO_CAR, 0, TITLE), Radio.SILENCE)
    T.wait(100)
    T.equal(T.events("lastfm.look_around")[1].payload, { x = 10, y = 20, z = 30 })
    T.unfake("ENTITY::GET_ENTITY_COORDS")
    T.fake("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", true)
end)

T.test("of the radios around, it hears the closest one with a song", function()
    local sample = read_among({ { 21, 3, true } })
    T.equal(sample, { title = 21, artist = ARTIST, position = 12.5, length = 200, is_modded = false })
    T.equal(read_among({ { 21, 3, true }, { 22, 8, true } }).title, 21)
    T.equal(read_among({ { 21, 8, true }, { 22, 3, true } }).title, 22) -- the player walked since the plugin looked
    T.equal(read_among({ { 21, 3, false }, { 22, 8, true } }).title, 22)
    T.equal(read_among({ { 0, 3, true }, { 22, 8, true } }).title, 22)
end)

T.test("a radio left behind, or gone, is silence", function()
    T.equal(read_among({ { 21, 14, true } }).title, 21)
    T.equal(read_among({ { 21, 40, true } }), Radio.SILENCE)

    T.fake("ENTITY::DOES_ENTITY_EXIST", "b", false)
    T.fake_seq("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", { false, true })
    T.equal(tune(NO_CAR, 0, TITLE), Radio.SILENCE)
    T.fake("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", true)
end)

T.test("the radio of a car only counts from outside while its engine runs", function()
    T.fake("ENTITY::IS_ENTITY_A_VEHICLE", "b", true)
    T.fake("VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING", "b", false)
    T.equal(read_among({ { 21, 3, true } }), Radio.SILENCE)
    T.fake("VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING", "b", true)
    T.equal(read_among({ { 21, 3, true } }).title, 21)
    T.unfake("ENTITY::IS_ENTITY_A_VEHICLE")
end)

T.test("another mod's station is the same from outside the car, and a club has its own", function()
    Settings.toggle("include_mods") -- off
    T.fake("ENTITY::IS_ENTITY_A_VEHICLE", "b", true)
    T.fake("VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING", "b", true)
    T.equal(read_among({ { 21, 3, true } }, MOD_STATION), Radio.SILENCE)
    Settings.toggle("include_mods")
    local sample = read_among({ { 21, 3, true } }, MOD_STATION)
    T.equal({ sample.title, sample.position, sample.is_modded }, { 21, -1, true })
    T.unfake("ENTITY::IS_ENTITY_A_VEHICLE")

    Settings.toggle("include_mods") -- off
    sample = read_among({ { 21, 3, true } }, CLUB_STATION)
    T.equal({ sample.title, sample.position, sample.is_modded }, { 21, 12.5, false })
    Settings.toggle("include_mods")
end)

T.test("in a car, the radios around don't count", function()
    T.equal(read_among({ { 21, 3, true } }).title, 21)
    T.fake_seq("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", { false, true }) -- the car, and whatever is asked next
    T.equal(tune(CAR, STATION, TITLE), Radio.SILENCE)
    T.fake("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", true)
end)

T.test("the station of a club doesn't pass to the headphones", function()
    Settings.toggle("include_mods") -- off
    T.equal(read_among({ { TITLE + 2, 3, true } }, CLUB_STATION).title, TITLE + 2)
    T.equal(tune(NO_CAR, 0, TITLE + 2).title, TITLE + 2)
    Settings.toggle("include_mods")
end)

T.test("a talk show on the headphones comes before the radios of the world", function()
    T.clear_events()
    T.equal(tune(NO_CAR, STATION, 0), Radio.SILENCE)
    T.wait(100)
    T.equal(#T.events("lastfm.look_around"), 0)
end)

T.test("a source the player turned off is silence", function()
    local function without(name: Settings.Name, car: number): any
        Settings.toggle(name)
        local sample = tune(car, STATION, TITLE)
        Settings.toggle(name)
        return sample
    end
    T.equal(without("car_radio", CAR), Radio.SILENCE)
    T.equal(without("car_radio", NO_CAR).title, TITLE)
    T.equal(without("headphones", NO_CAR), Radio.SILENCE)
    T.equal(without("headphones", CAR).title, TITLE)

    T.fake("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", false)
    T.clear_events()
    T.equal(without("world_radios", NO_CAR), Radio.SILENCE)
    T.wait(100)
    T.equal(#T.events("lastfm.look_around"), 0)
    T.fake("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", true)
end)

T.test("a talk show is silence", function()
    T.equal(tune(CAR, STATION, 0), Radio.SILENCE)
end)

T.test("paused, it hears nothing", function()
    T.equal(Radio.read(), nil)
end)
