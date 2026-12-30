-- What the player hears: the radio of the car they are in, their headphones, or a radio of the world nearby.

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

local WORLD_RANGE = 28 -- metres: a little more than the plugin looks for, or a radio at the edge would come and go
local world_radios: { any } = {}

-- What a song needs to count when it comes from the radios of the world. The strength of a radio is its volume, which the
-- game gives without the distance, over the metres to it. All of this was tuned by ear, saying in the game how it sounded.
local LIMITS: { [Settings.WorldLevel]: { strength: number, distance: number } } = {
    all = { strength = 0.0285, distance = WORLD_RANGE },
    near = { strength = 0.0665, distance = WORLD_RANGE },
    beside = { strength = 0.0285, distance = 3 },
}
local SLACK = 1.2 -- the song already heard may be this much weaker and farther, or it would come and go at the edge
local THROUGH_WALLS = 0.3 -- what is left of the strength when the player and the radio aren't in the same building
local FROM_CLOSED_CAR = 0.5 -- and when no door is open. It sounds muffled even from beside the car
local USUAL_VOLUME = 0.3 -- when the game doesn't say, or says 0, like in some shops with music
local MAX_VOLUME = 2 -- above it, it isn't a volume

type Nearby = { radio: any, distance: number }

local NONE = { radio = nil :: any, title = 0 }
local held = NONE -- the last one that passed the limits

local Radio = { SILENCE = SILENCE }

vise.events.on("lastfm.world_radios", function(message: any)
    world_radios = {}
    for _, hex in message.handles do
        local handle = string.gsub(hex, "%x%x", function(byte: string)
            return string.char(tonumber(byte, 16) :: number)
        end)
        table.insert(world_radios, handle)
    end
end)

local function position_of(entity: any): (number, number, number)
    return vise.native.call("ENTITY::GET_ENTITY_COORDS", "h,b->v3", entity, true)
end

local function read_station(source: any): number
    local station = vise.native.call("AUDIO::_GET_ENTITY_RADIO_STATION", "h->u32", source)
    return if NO_STATION[station] then 0 else station
end

-- When the game doesn't say the station, it is still the one where this song was last heard.
local function find_station(source: any, title: number): number
    local station = vise.native.call("AUDIO::_GET_PLAYER_RADIO_STATION_HASH", "->u32")
    if NO_STATION[station] then -- with headphones, the game may only know the one of the player's own body
        station = read_station(source)
    end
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

local function is_on(source: any): boolean
    return vise.native.call("AUDIO::_GET_ENTITY_RADIO_IS_ON", "h,b->b", source, false)
end

-- The game goes on naming the station's song with the radio off or the headphones away.
local function find_title(source: any): number
    return if is_on(source) then vise.native.call("AUDIO::_FIND_ENTITY_RADIO_SONG_TEXT", "h->u32", source) else 0
end

local function is_vehicle(entity: any): boolean
    return vise.native.call("ENTITY::IS_ENTITY_A_VEHICLE", "h->b", entity)
end

-- The radio of a parked car stays on for the game, and nobody hears it.
local function is_parked(radio: any): boolean
    return is_vehicle(radio) and not vise.native.call("VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING", "h->b", radio)
end

local function find_world_radios(player: any): { Nearby }
    local x, y, z = position_of(player)
    vise.events.emit("lastfm.look_around", { x = x, y = y, z = z }) -- the answer comes in a later frame, for the next time

    local found = {}
    for _, radio in world_radios do
        if vise.native.call("ENTITY::DOES_ENTITY_EXIST", "h->b", radio) then
            local radio_x, radio_y, radio_z = position_of(radio)
            local distance = math.sqrt((x - radio_x) ^ 2 + (y - radio_y) ^ 2 + (z - radio_z) ^ 2)
            table.insert(found, { radio = radio, distance = distance })
        end
    end
    return found
end

local function find_world_title(radio: any): number
    return if is_parked(radio) then 0 else find_title(radio)
end

local function volume_of(radio: any): number
    local volume = vise.native.call("AUDIO::_GET_ENTITY_RADIO_LOUDNESS", "h->f32", radio)
    return if volume > 0 and volume <= MAX_VOLUME then volume else USUAL_VOLUME
end

local function interior_of(entity: any): number
    return vise.native.call("INTERIOR::GET_INTERIOR_FROM_ENTITY", "h->i32", entity) -- 0 outside
end

local function is_closed_car(radio: any): boolean
    if not is_vehicle(radio) or vise.native.call("VEHICLE::GET_NUMBER_OF_VEHICLE_DOORS", "h->i32", radio) == 0 then
        return false
    end
    for door = 0, 3 do
        if vise.native.call("VEHICLE::GET_VEHICLE_DOOR_ANGLE_RATIO", "h,i32->f32", radio, door) > 0.1 then
            return false
        end
    end
    return true
end

-- Returns 0 for the ones that can't be heard well when only those count.
local function strength_of(near: Nearby, interior: number, level: Settings.WorldLevel): number
    local strength = volume_of(near.radio) / math.max(near.distance, 1)
    if interior_of(near.radio) ~= interior then
        strength *= THROUGH_WALLS
    end
    if is_closed_car(near.radio) then
        strength *= if level == "near" then 0 else FROM_CLOSED_CAR
    end
    return strength
end

-- The song that sounds the strongest, of those within the limits. Many speakers may play the same one, and together they
-- sound louder. Some speakers are on and never have any.
local function find_world_radio(player: any): (any, number)
    local level, interior = Settings.world_level(), interior_of(player)
    local limits = LIMITS[level]
    local songs: { [number]: { radio: any, power: number, is_held: boolean } } = {}
    for _, near in find_world_radios(player) do
        local title = find_world_title(near.radio)
        -- The same speaker goes on to another song.
        local is_held = title == held.title or near.radio == held.radio
        if title ~= 0 and near.distance <= limits.distance * (if is_held then SLACK else 1) then
            local song = songs[title] or { radio = near.radio, power = 0, is_held = false }
            song.power += strength_of(near, interior, level) ^ 2
            song.is_held = song.is_held or is_held
            songs[title] = song
        end
    end

    local strongest, strongest_title, strongest_strength = nil, 0, limits.strength
    for title, song in songs do
        local strength = math.sqrt(song.power) * (if song.is_held then SLACK else 1)
        if strength >= strongest_strength then
            strongest, strongest_title, strongest_strength = song.radio, title, strength
        end
    end
    held = { radio = strongest, title = strongest_title }
    return strongest, strongest_title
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
    local kind: Settings.Name = if source == car then "car_radio"
        elseif is_on(player) then "headphones" -- even a talk show on them comes before the radios of the world
        else "world_radios"
    local is_world = kind == "world_radios"
    if not is_world then
        held = NONE
    end
    if not Settings.get(kind) then
        return SILENCE
    end

    local title: number
    if is_world then
        source, title = find_world_radio(player)
    else
        title = find_title(source)
    end
    if title == 0 then
        return SILENCE
    end

    local station = if is_world then read_station(source) else find_station(source, title)
    -- The places of the world have stations of their own, which aren't from mods.
    local is_modded = (not is_world or is_vehicle(source)) and is_mod_station(source, station)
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
