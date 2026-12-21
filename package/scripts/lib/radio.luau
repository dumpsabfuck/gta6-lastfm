-- What the player hears: the radio of the car they are in, or their headphones.

local Game = require("@/game")
local Settings = require("@/settings")

export type Sample = {
    title: number, -- labels, 0 for none
    artist: number,
    position: number, -- seconds, -1 when the game doesn't say
    length: number, -- seconds, 0 when the game doesn't say
    is_modded: boolean, -- the song comes from another mod
}

local SILENCE: Sample = { title = 0, artist = 0, position = -1, length = 0, is_modded = false }

local GAME_STATIONS: { [number]: boolean } = {}
for _, name in {
    "afrobank_fm", "back_country", "circoloco", "cocoteo_fm", "dirty_south_classics", "emotion", "flash_fm",
    "gloriana_blues", "honey_fm", "kaleidoscope_fm", "la_ola", "leonida_jazz_radio", "mudclub", "on_u",
    "stockyard_fm", "symphony_fm", "the_chamber", "the_vault", "the_wipe", "v_rock", "vcrr", "vice_city_fm",
    "wktt", "wwfm",
} do
    GAME_STATIONS[vise.joaat("radio_" .. name)] = true
end

local NO_STATION = { [0] = true, [0xFFFFFFFF] = true, [vise.joaat("OFF")] = true }

local last_timer = 0
local last_heard = { title = 0, station = 0, source = nil :: any }

local Radio = { SILENCE = SILENCE }

-- With headphones, the game may only know the station of the player's own body.
local function read_station(source: any): number
    local station = vise.native.call("AUDIO::_GET_PLAYER_RADIO_STATION_HASH", "->u32")
    if NO_STATION[station] then
        station = vise.native.call("AUDIO::_GET_ENTITY_RADIO_STATION", "h->u32", source)
    end
    return if NO_STATION[station] then 0 else station
end

-- When the game doesn't say the station, it is still the one where this song was last heard.
local function find_station(source: any, title: number): number
    local station = read_station(source)
    if station ~= 0 then
        last_heard = { title = title, station = station, source = source }
    elseif last_heard.title == title then
        station = last_heard.station
        last_heard.source = source
    end
    return station
end

-- And for another song, most likely the one this car, or these headphones, were on.
local function is_mod_station(source: any, station: number): boolean
    if station == 0 and last_heard.source == source then
        station = last_heard.station
    end
    return station ~= 0 and not GAME_STATIONS[station]
end

-- The game goes on naming the station's song with the radio off or the headphones away.
local function find_title(source: any): number
    local is_audible = vise.native.call("AUDIO::_GET_ENTITY_RADIO_IS_ON", "h,b->b", source, false)
    return if is_audible then vise.native.call("AUDIO::_FIND_ENTITY_RADIO_SONG_TEXT", "h->u32", source) else 0
end

-- Returns nil while the game is paused.
function Radio.read(): Sample?
    local timer = vise.native.call("MISC::GET_GAME_TIMER", "->i32")
    if timer == last_timer then
        return nil
    end
    last_timer = timer

    local player = vise.native.call("PLAYER::PLAYER_PED_ID", "->h")
    if not Game.exists(player) then
        return SILENCE
    end

    local car = vise.native.call("PED::GET_VEHICLE_PED_IS_USING", "h,b->h", player, false)
    local source = if Game.exists(car) then car else player
    local title = find_title(source)
    if title == 0 then
        return SILENCE
    end

    local station = find_station(source, title)
    local is_modded = is_mod_station(source, station)
    if is_modded and not Settings.get("include_mods") then
        return SILENCE
    end

    local position, length = -1, 0
    if station ~= 0 and not is_modded then -- on a mod's station, these are of the game's song it plays over
        length = vise.native.call("AUDIO::_GET_CURRENT_TRACK_DURATION", "u32->f32", station)
        if length > 0 then
            position = vise.native.call("AUDIO::_GET_CURRENT_TRACK_TIME", "u32->f32", station)
        end
    end

    return {
        title = title,
        artist = vise.native.call("AUDIO::_FIND_ENTITY_RADIO_ARTIST_TEXT", "h->u32", source),
        position = position,
        length = length,
        is_modded = is_modded,
    }
end

return Radio
