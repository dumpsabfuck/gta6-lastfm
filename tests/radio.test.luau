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

T.test("of the radios around, all as loud, it hears the closest one with a song", function()
    local sample = read_among({ { 21, 3, true } })
    T.equal(sample, { title = 21, artist = ARTIST, position = 12.5, length = 200, is_modded = false })
    T.equal(read_among({ { 21, 3, true }, { 22, 8, true } }).title, 21)
    T.equal(read_among({ { 21, 8, true }, { 22, 3, true } }).title, 22) -- the player walked since the plugin looked
    T.equal(read_among({ { 21, 3, false }, { 22, 8, true } }).title, 22)
    T.equal(read_among({ { 0, 3, true }, { 22, 8, true } }).title, 22)
end)

T.test("a radio left behind, or gone, is silence", function()
    T.equal(read_among({ { 21, 10, true } }).title, 21)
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

-- Like read_among, for these radios, all on: { title, metres away, volume, its building or 0 }.
local function read_at(level: Settings.WorldLevel, radios: { any }, building: number?): number
    local around, volumes, buildings = {}, {}, { building or 0 } -- the player comes first
    for _, radio in radios do
        table.insert(around, { radio[1], radio[2], true })
        table.insert(volumes, radio[3])
        table.insert(buildings, radio[4] or 0)
    end
    Settings.set_world_level(level)
    T.fake_seq("AUDIO::_GET_ENTITY_RADIO_LOUDNESS", "f32", volumes)
    T.fake_seq("INTERIOR::GET_INTERIOR_FROM_ENTITY", "i32", buildings)
    local title = read_among(around).title
    T.unfake("AUDIO::_GET_ENTITY_RADIO_LOUDNESS")
    T.unfake("INTERIOR::GET_INTERIOR_FROM_ENTITY")
    Settings.set_world_level("all")
    return title
end

local function forget_world()
    read_at("near", { { 0, 3, 1 } })
end

-- How these radios sound after walking away from them, all with the same song.
local function check_heard(expected: string, radios: { any }, building: number?)
    local heard = "none"
    for _, level in { "all", "near" } :: { Settings.WorldLevel } do
        forget_world()
        read_at(level, { { 21, 1, 1 } })
        if read_at(level, radios, building) ~= 0 then
            heard = if level == "near" then "well" else "faint"
        end
    end
    T.equal(heard, expected, string.format("%.2f m, volume %.2f", radios[1][2], radios[1][3]))
end

local function set_car(doors: number, angle: number)
    T.fake("ENTITY::IS_ENTITY_A_VEHICLE", "b", true)
    T.fake("VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING", "b", true)
    T.fake("VEHICLE::GET_NUMBER_OF_VEHICLE_DOORS", "i32", doors)
    T.fake("VEHICLE::GET_VEHICLE_DOOR_ANGLE_RATIO", "f32", angle)
end

local function unset_car()
    T.unfake("ENTITY::IS_ENTITY_A_VEHICLE")
    T.unfake("VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING")
    T.unfake("VEHICLE::GET_NUMBER_OF_VEHICLE_DOORS")
    T.unfake("VEHICLE::GET_VEHICLE_DOOR_ANGLE_RATIO")
end

-- The distances and volumes of these three tests are from the game, with how the radios sounded there.
T.test("radios are heard by how loud they are for their distance", function()
    check_heard("well", { { 21, 5.21, 0.25 }, { 21, 5.61, 0.25 }, { 21, 9.06, 0.25 }, { 21, 9.28, 0.25 } })
    check_heard("faint", { { 21, 5.39, 0.25 }, { 21, 9.12, 0.25 } })
    check_heard("faint", { { 21, 11.94, 0.25 }, { 21, 11.98, 0.25 } })
    check_heard("none", { { 21, 10.98, 0.25 } })
end)

T.test("a wall in between takes most of it", function()
    local BUILDING = 54273
    check_heard("well", { { 21, 3.72, 0.2, BUILDING }, { 21, 4.94, 0.2, BUILDING } }, BUILDING)
    check_heard("faint", { { 21, 5.44, 0.2, BUILDING }, { 21, 7.29, 0.2, BUILDING } }, BUILDING)
    check_heard("none", { { 21, 5.88, 0.2, BUILDING }, { 21, 10.03, 0.2, BUILDING } })
    check_heard("well", { { 21, 4.97, 0, BUILDING }, { 21, 5.16, 0, BUILDING } }, BUILDING) -- some shops say 0
    check_heard("faint", { { 21, 3.9, 0, BUILDING }, { 21, 7.22, 0, BUILDING }, { 21, 10.52, 0, BUILDING } })
    check_heard("none", { { 21, 6.19, 0, BUILDING }, { 21, 11.52, 0, BUILDING }, { 21, 11.76, 0, BUILDING } })
end)

T.test("a car is only heard well with a door open", function()
    set_car(4, 0)
    check_heard("faint", { { 21, 1.39, 0.75 } })
    check_heard("faint", { { 21, 14.46, 0.75 } })
    check_heard("none", { { 21, 20, 0.75 } })
    check_heard("none", { { 21, 7, 0.75 } }, 54273) -- from inside a building
    T.equal(read_at("beside", { { 21, 1.39, 0.75 } }), 21)

    set_car(4, 1)
    check_heard("well", { { 21, 8.3, 0.75 } })
    check_heard("faint", { { 21, 15.95, 0.75 } })
    set_car(0, 0) -- a motorcycle
    check_heard("well", { { 21, 8.3, 0.75 } })
    unset_car()
end)

T.test("of two closed cars, it hears the closest one", function()
    set_car(4, 0)
    for _, level in { "all", "beside" } :: { Settings.WorldLevel } do
        forget_world()
        T.equal(read_at(level, { { 21, 1.4, 0.75 }, { 22, 2.8, 0.75 } }), 21)
    end
    T.equal(read_at("all", { { 21, 10, 0.75 }, { 22, 2, 0.75 } }), 22)
    unset_car()
end)

T.test("speakers with the same song are heard over a closer one alone", function()
    forget_world()
    T.equal(read_at("all", { { 21, 4, 0.5 }, { 22, 5, 0.5 } }), 21)
    forget_world()
    T.equal(read_at("all", { { 21, 4, 0.5 }, { 22, 5, 0.5 }, { 22, 5, 0.5 } }), 22)
end)

T.test("a loud radio far away is heard over a quiet one nearby", function()
    for _, level in { "all", "near" } do
        forget_world()
        T.equal(read_at(level, { { 21, 3, 0.1 }, { 22, 12, 1 } }), 22)
        forget_world()
        T.equal(read_at(level, { { 21, 2, 0.5 }, { 22, 12, 1 } }), 21)
    end
end)

T.test("the ones beside the player are close, however loud the others are", function()
    forget_world()
    T.equal(read_at("beside", { { 21, 6, 1 } }), 0)
    T.equal(read_at("beside", { { 21, 2, 0.02 } }), 0)
    T.equal(read_at("beside", { { 22, 2, 0.1 }, { 21, 6, 1 } }), 22)
end)

T.test("without a volume to trust, it is the usual one", function()
    for _, volume in { 0, -1, 1e9 } do
        check_heard("well", { { 21, 5, volume } })
        check_heard("faint", { { 21, 6, volume } })
        check_heard("none", { { 21, 13, volume } })
    end

    forget_world()
    Settings.set_world_level("near")
    T.fake("AUDIO::_GET_ENTITY_RADIO_LOUDNESS", "u32", 0x7FC00000) -- not a number
    T.equal(read_among({ { 21, 4, true } }).title, 21)
    T.unfake("AUDIO::_GET_ENTITY_RADIO_LOUDNESS")
    Settings.set_world_level("all")
end)

T.test("a radio at the edge doesn't come and go", function()
    forget_world()
    T.equal(read_at("near", { { 21, 8, 0.5 } }), 0) -- not enough to come in
    T.equal(read_at("near", { { 21, 7, 0.5 } }), 21)
    T.equal(read_at("near", { { 21, 8, 0.5 } }), 21) -- but enough to stay
    T.equal(read_at("near", { { 22, 8, 0.5 } }), 22) -- on its next song too
    T.equal(read_at("near", { { 22, 10, 0.5 } }), 0)
    T.equal(read_at("near", { { 22, 8, 0.5 } }), 0)

    T.equal(read_at("beside", { { 21, 3.5, 1 } }), 0)
    T.equal(read_at("beside", { { 21, 2.5, 1 } }), 21)
    T.equal(read_at("beside", { { 21, 3.5, 1 } }), 21)
    T.equal(read_at("beside", { { 21, 4, 1 } }), 0)
end)

T.test("between two radios about as strong, it stays with the one it was hearing", function()
    forget_world()
    T.equal(read_at("near", { { 21, 4, 0.5 }, { 22, 5, 0.5 } }), 21)
    T.equal(read_at("near", { { 21, 5, 0.5 }, { 22, 4.5, 0.5 } }), 21)
    T.equal(read_at("near", { { 21, 8, 0.5 }, { 22, 3, 0.5 } }), 22)
end)

T.test("a song goes on from a speaker to the next one", function()
    forget_world()
    T.equal(read_at("near", { { 21, 7, 0.5 } }), 21)
    T.equal(read_at("near", { { 0, 3, 0.5 }, { 21, 8, 0.5 } }), 21)
end)

T.test("another level counts from the next reading, with the song going on", function()
    forget_world()
    local radios = { { 21, 9, 0.8 } }
    T.equal(read_at("all", radios), 21)
    T.equal(read_at("near", radios), 21)
    T.equal(read_at("beside", radios), 0)
    T.equal(read_at("near", radios), 21)
end)

T.test("the level is only for the radios of the world", function()
    Settings.set_world_level("beside")
    T.fake("AUDIO::_GET_ENTITY_RADIO_LOUDNESS", "f32", 0.01)
    T.fake("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", true)
    T.equal(tune(CAR, STATION, TITLE).title, TITLE)
    T.equal(tune(NO_CAR, STATION, TITLE).title, TITLE)
    T.unfake("AUDIO::_GET_ENTITY_RADIO_LOUDNESS")
    Settings.set_world_level("all")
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
    T.fake("ENTITY::GET_ENTITY_COORDS", "v3", 10, 20, 30)
    T.clear_events()
    T.equal(without("world_radios", NO_CAR), Radio.SILENCE)
    T.unfake("ENTITY::GET_ENTITY_COORDS")
    T.wait(100) -- the mod itself may look around in here, from somewhere else
    for _, event in T.events("lastfm.look_around") do
        T.equal(event.payload.x ~= 10, true)
    end
    T.fake("AUDIO::_GET_ENTITY_RADIO_IS_ON", "b", true)
end)

T.test("a talk show is silence", function()
    T.equal(tune(CAR, STATION, 0), Radio.SILENCE)
end)

T.test("paused, it hears nothing", function()
    T.equal(Radio.read(), nil)
end)
