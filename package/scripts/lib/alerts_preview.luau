-- The alerts that are on, for the app to show on a small screen where the game does, and in the same letters.

local Draw = require("ui_kit_draw")

local FONT = require("@/font")
local HudLine = require("@/hud_line")
local Language = require("@/language")
local Letters = require("@/letters")
local Settings = require("@/settings")

local WHITE = { 255, 255, 255, 1 }

local EDGE = 14 -- from the alerts to the side of the screen
local SONG_Y, NOTICE_Y = 14, 122 -- the top of one, and the middle of the other
local SIZE = 0.5 -- of the game's. In proportion to the screen it would be 0.31, where the letters fall apart
local ICON = 31 * SIZE
local FADE = 0.25 -- seconds, when a switch is pressed

-- In units of the game's screen, measured on one of its notices.
local TEXT_X, BASELINE = 84, 18
local ROOM = 900

local OUR_FONT = FONT.fonts[1]
local OUR_BASELINE = 34 -- in pixels, from the top of a letter
local OUR_SCALE = 1.52 -- makes the capitals as high as the game's

local opacity: { [string]: number } = {} -- of each alert
local game_sheet: Letters.Sheet? = nil -- until the plugin draws it, and it may not

local AlertsPreview = {}

vise.events.on("lastfm.notice_letters", function(message: any)
    game_sheet = Letters.read(message)
end)

local function make_our_sheet(): Letters.Sheet
    local letters = {}
    for code, glyph in OUR_FONT.glyphs do
        local x, y, width, height, left, advance = table.unpack(glyph :: { number })
        letters[code] = { x, y, width, height, left, -OUR_BASELINE, advance }
    end
    return { width = FONT.width, height = FONT.height, outline = 0, scale = OUR_SCALE, letters = letters }
end
local our_sheet = make_our_sheet()

function AlertsPreview.update(elapsed: number)
    for _, name in { "announce_songs", "notify" } do
        local to = if Settings.get(name :: Settings.Name) then 1 else 0
        local from, step = opacity[name] or to, elapsed / FADE
        opacity[name] = math.clamp(to, from - step, from + step)
    end
end

local function draw_notice(text: string, right: number, middle: number)
    local icon = Draw.picture("@/assets/icon.png")
    if icon then
        Draw.image(icon, right - ICON, middle - ICON / 2, ICON, ICON)
    end
    our_sheet.picture = Draw.picture("@/assets/font.png")
    if not our_sheet.picture then
        return
    end
    local line = Letters.lay_out(text, if game_sheet then { game_sheet, our_sheet } else { our_sheet }, ROOM)
    local x = right / Letters.scale - TEXT_X - line.width
    local y = middle / Letters.scale + BASELINE
    for _, piece in line.pieces do
        Letters.draw_part(piece.sheet, piece.letter, x + piece.x, y + piece.y, WHITE, 0)
    end
end

local function draw_alert(name: string, draw: () -> ())
    if opacity[name] > 0 then
        Draw.set_alpha(opacity[name])
        Letters.resize(SIZE, draw)
        Draw.set_alpha(1)
    end
end

-- `right` and `top` are of the screen.
function AlertsPreview.draw(song: any, right: number, top: number)
    local texts = Language.app()
    right -= EDGE
    draw_alert("announce_songs", function()
        local title = if song then song.title else texts.sample_song
        HudLine.draw_sample(title, if song and song.heard then song.heard else 0, right, top + SONG_Y)
    end)
    draw_alert("notify", function()
        local text = if song then `+ {song.artist} - {song.title}` else Language.app_scrobbles(2)
        draw_notice(text, right, top + NOTICE_Y)
    end)
end

return AlertsPreview
