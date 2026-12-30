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
local ICON = 31
local SPEED = 9 -- how much of what is left an alert comes or goes in a second
local SLIDE = 12 -- how far it comes from. It stays inside the screen

-- In units of the game's screen, measured on one of its notices.
local TEXT_X, BASELINE = 84, 18
local ROOM = 900

local OUR_FONT = FONT.fonts[1]
local OUR_BASELINE = 34 -- in pixels, from the top of a letter
local OUR_SCALE = 1.52 -- makes the capitals as high as the game's

local shown: { [string]: number } = { announce_songs = 1, notify = 1 } -- how much of each alert there is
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
    for name, amount in shown do
        local to = if Settings.get(name :: Settings.Name) then 1 else 0
        shown[name] = amount + (to - amount) * math.min(elapsed * SPEED, 1)
    end
end

-- The alert comes in again, to say which one it is.
function AlertsPreview.replay(name: string)
    shown[name] = 0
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
    local x = right / Letters.SCALE - TEXT_X - line.width
    local y = middle / Letters.SCALE + BASELINE
    for _, piece in line.pieces do
        Letters.draw_part(piece.sheet, piece.letter, x + piece.x, y + piece.y, WHITE, 0)
    end
end

local function draw_alert(name: string, draw: (right: number) -> (), right: number)
    local amount = shown[name]
    if amount < 0.02 then
        return
    end
    Draw.set_alpha(amount)
    draw(right + (1 - amount) * SLIDE)
    Draw.set_alpha(1)
end

-- `right` and `top` are of the screen.
function AlertsPreview.draw(song: any, right: number, top: number)
    local texts = Language.app()
    right -= EDGE
    draw_alert("announce_songs", function(at: number)
        local title = if song then song.title else texts.sample_song
        HudLine.draw_sample(title, if song and song.heard then song.heard else 0, at, top + SONG_Y)
    end, right)
    draw_alert("notify", function(at: number)
        local text = if song then `+ {song.artist} - {song.title}` else Language.app_scrobbles(2)
        draw_notice(text, at, top + NOTICE_Y)
    end, right)
end

return AlertsPreview
