-- The song that is playing: all of it at home, and the parts that the login shows too.

local Draw = require("ui_kit_draw")

local Language = require("@/language")
local Text = require("@/text")

local RED = { 186, 0, 0, 1 }
local LIGHT_RED = { 208, 35, 43, 1 }
local PINK = { 255, 110, 110, 1 }
local WHITE = { 255, 255, 255, 1 }
local GREY = { 170, 170, 176, 1 }
local LIGHT_GREY = { 208, 208, 214, 1 }
local DARK_GREY = { 90, 90, 96, 1 }

local TITLE_SIZE, LONG_TITLE_SIZE, TITLE_GAP = 56, 42, 6
local BIGGEST_COVER = 260
local DISC_ON_COVER = 0.54 -- of its side
local BELOW_TITLE = 128 -- what the rest of the song takes, with the space between it and the cover
local MARGIN = 36 -- the least there is above the cover and below the bar
local SILENCE_HEIGHT = 277

local now = 0

local SongView = {}

function SongView.update(elapsed: number)
    now += elapsed
end

-- The title in up to two lines, broken between words, and their size.
function SongView.split_title(title: string, room: number, size: number, long_size: number): ({ string }, number)
    if Text.width(title, size) <= room then
        return { title }, size
    end

    local words = string.split(title, " ")
    local count = 1
    while count < #words and Text.width(table.concat(words, " ", 1, count + 1), long_size) <= room do
        count += 1
    end
    local lines = { table.concat(words, " ", 1, count) }
    if count < #words then
        table.insert(lines, table.concat(words, " ", count + 1))
    end
    return lines, long_size
end

-- Four bars that move while a song plays.
function SongView.draw_disc(x: number, y: number, size: number, is_playing: boolean)
    local unit = size / 60
    Draw.shape("circle", x, y, size, size, if is_playing then RED else DARK_GREY)
    for index = 1, 4 do
        local height, top = 5, 28
        if is_playing then
            height = 28 * (0.3 + 0.7 * math.abs(math.sin(now * (1.9 + index * 0.6) + index * index)))
            top = 44 - height
        end
        Draw.rect(x + (9 + index * 7.5) * unit, y + top * unit, 4.5 * unit, height * unit, WHITE)
    end
end

local function draw_silence(top: number, bottom: number, width: number)
    local texts, center, room = Language.app(), width / 2, width - 100
    local y = (top + bottom - SILENCE_HEIGHT) / 2
    SongView.draw_disc(center - 70, y, 140, false)
    Text.write_centered(texts.silence, center, y + 168, { size = 56, color = WHITE, room = room })
    Text.write_centered(texts.what_counts, center, y + 242, { size = 30, color = GREY, room = room })
end

-- The plugin sends the cover with its corners already round. Until it does, and when there is none, the disc stands in.
local function draw_cover(cover: any, x: number, y: number, side: number)
    if cover then
        Draw.image(cover, x, y, side, side)
        return
    end
    local plate = Draw.picture("@/assets/cover.png")
    if plate then
        Draw.image(plate, x, y, side, side, DARK_GREY)
    end
    local disc = side * DISC_ON_COVER
    SongView.draw_disc(x + (side - disc) / 2, y + (side - disc) / 2, disc, true)
end

-- In the middle of the space between `top` and `bottom`. The cover shrinks when the texts leave it less.
function SongView.draw(song: any, top: number, bottom: number, width: number)
    if not song then
        draw_silence(top, bottom, width)
        return
    end

    local center, room = width / 2, width - 100
    local title, size = SongView.split_title(song.title, room, TITLE_SIZE, LONG_TITLE_SIZE)
    local line_height = size + TITLE_GAP
    local texts_height = #title * line_height + BELOW_TITLE
    local side = math.min(bottom - top - texts_height - 2 * MARGIN, BIGGEST_COVER)
    local y = (top + bottom - side - texts_height) / 2
    draw_cover(song.cover, center - side / 2, y, side)

    local title_y = y + side + 16
    local artist_y = title_y + #title * line_height + 2
    if song.heard then
        Draw.rect(60, artist_y + 102, width - 120, 8, DARK_GREY)
        Draw.rect(60, artist_y + 102, (width - 120) * song.heard / 100, 8, LIGHT_RED)
    end

    for index, line in title do
        local line_y = title_y + (index - 1) * line_height
        Text.write_centered(line, center, line_y, { size = size, color = WHITE, room = room })
    end
    Text.write_centered(song.artist, center, artist_y, { size = 34, color = LIGHT_GREY, room = room })
    local plays, color = Language.app().looking_up, GREY
    if song.plays then
        plays, color = Language.app_plays(song.plays), PINK
    end
    Text.write_centered(plays, center, artist_y + 46, { size = 32, color = color, room = room })
end

return SongView
