-- The song on the HUD: one more line under the money, looking like it, with the way to the scrobble
-- around the icon. It shows under whatever money is there when the player presses the arrow that brings it, and alone for
-- a while when a new song starts, as the game shows the bank alone when it changes, unless the player turned that off.
-- The plugin says where the money is.

local Draw = require("ui_kit_draw")
local Game = require("ui_kit_game")

local GameState = require("@/game")
local Art = require("@/hud_art")
local Settings = require("@/settings")
local Text = require("@/text")

-- A letter is { x, y, width, height, left, top, advance }.
type Sheet = {
    picture: Draw.Picture?,
    width: number,
    height: number,
    outline: number, -- how far down the outline of a letter is
    letters: { [number]: { number } },
}
type Piece = { sheet: Sheet, letter: { number }, x: number }

local SCALE = 0.5 -- the game counts 2160 to a screen, and VISE 1080
-- From the right end and the top of the line, measured on the game's own.
local ICON_X, ICON_Y = 34, 34.5
local TEXT_X, TEXT_Y = 87.5, 52.7
local ROOM = 900
local WHITE, BLACK = { 249, 249, 249, 1 }, { 17, 17, 17, 1 }
local RED = { 235, 48, 56, 1 }
local GREY, TEXT_GREY = { 112, 112, 112, 1 }, { 102, 102, 102, 1 } -- in stores, like the money that won't pay
local ELLIPSIS, MISSING, SPACE = 0x2026, string.byte("?"), string.byte(" ")
local ALONE_FOR, FADE_IN, FADE_OUT = 5, 0.25, 0.5 -- seconds
local PRESSED_FOR = 11 -- about as long as the game shows the money, which at home never leaves
local ANSWER_WITHIN = 1 -- without money by then, the game ignored the arrow
local LETTERS_WITHIN = 2 -- the plugin takes less than one, when it finds them
local REVEAL_HUD = 0xCF8A4ECA -- the arrow, whatever button the player has for it

local art: Sheet = { picture = nil, width = Art.width, height = Art.height, outline = Art.outline, letters = Art.letters }
local game_letters: Sheet? = nil -- until the plugin draws them, and it may not find them
local money = {
    opacity = 0,
    right = 0,
    top = 0,
    is_choosing = false,
    home_right = 0,
    home_top = 0,
    plugin_draws = false,
}
local title = ""
local pieces: { Piece } = {}
local text_width = 0
local song_shown: string? = nil
local since_song = math.huge
local waited = 0 -- for the game's letters
local goes_with_money = false -- the song started under money that came by itself
local since_press = math.huge
local was_pressed = false
local for_plugin: { string }? = nil -- the parts, while they are laid out for the plugin to draw
local told_parts: string? = nil -- nil when the plugin shows nothing

local HudLine = {}

vise.events.on("lastfm.money", function(new_money: any)
    money = new_money
end)

vise.events.on("lastfm.letters", function(message: any)
    local letters = {}
    for _, text in message.letters do -- the code, and then the letter
        local numbers = {}
        for number in string.gmatch(text, "%S+") do
            table.insert(numbers, tonumber(number) :: number)
        end
        letters[table.remove(numbers, 1) :: number] = numbers
    end
    message.letters = letters
    game_letters = message
    title = ""
end)

local function find(code: number): (Sheet, { number })
    if game_letters and game_letters.letters[code] then
        return game_letters, game_letters.letters[code]
    end
    return art, art.letters[code] or art.letters[MISSING]
end

local function advance_of(code: number): number
    local _, letter = find(code)
    return letter[7]
end

local function measure(codes: { number }): number
    local width = 0
    for _, code in codes do
        width += advance_of(code)
    end
    return width
end

local function lay_out(text: string)
    local codes = Text.to_codes(text)
    text_width = measure(codes)
    if text_width > ROOM then
        text_width += advance_of(ELLIPSIS)
        while text_width > ROOM or codes[#codes] == SPACE do
            text_width -= advance_of(table.remove(codes) :: number)
        end
        table.insert(codes, ELLIPSIS)
    end

    title = text
    pieces = {}
    local x = 0
    for _, code in codes do
        local sheet, letter = find(code)
        if code ~= SPACE then
            table.insert(pieces, { sheet = sheet, letter = letter, x = x })
        end
        x += letter[7]
    end
end

local function draw_part(sheet: Sheet, part: { number }, x: number, y: number, color: Draw.Color, down: number)
    local left, top, width, height = part[1], part[2] + down, part[3], part[4]
    if for_plugin then
        local source = if sheet == art then 0 else 1
        local red, green, blue = color[1], color[2], color[3]
        table.insert(for_plugin, `{source} {x} {y} {width} {height} {left} {top} {red} {green} {blue}`)
        return
    end
    Draw.image(sheet.picture :: Draw.Picture, x * SCALE, y * SCALE, width * SCALE, height * SCALE, color, {
        left / sheet.width,
        top / sheet.height,
        (left + width) / sheet.width,
        (top + height) / sheet.height,
    })
end

local function draw_icon(right: number, top: number, heard: number)
    local function draw_centered(part: { number }, color: Draw.Color)
        local x, y = right - ICON_X - part[3] / 2, top + ICON_Y - part[4] / 2
        draw_part(art, part, x, y, color, 0)
    end

    local color = if money.is_choosing then GREY else RED
    draw_centered(Art.disc, { 255, 255, 255, 1 })
    local ring = Art.rings[math.floor(#Art.rings * heard / 100)]
    if ring then
        draw_centered(ring, color)
    end
    draw_centered(Art.logo, color)
end

local function draw_text(right: number, top: number)
    local x, y = right - TEXT_X - text_width, top + TEXT_Y
    local text_color = if money.is_choosing then TEXT_GREY else WHITE
    for _, is_outline in { true, false } do -- all the outlines first, so that none covers a letter
        for _, piece in pieces do
            local sheet, letter = piece.sheet, piece.letter
            local color, down = if is_outline then BLACK else text_color, if is_outline then sheet.outline else 0
            draw_part(sheet, letter, x + piece.x + letter[5], y + letter[6], color, down)
        end
    end
end

-- {opacity, right, top, pieces}: where the line is, in units of the HUD, and its parts when they changed. Each part is a
-- text, because VISE drops an event with more than 512 values: whether it is from the game's letters, its place from the
-- line's, its size, its place in the picture and its color.
local function tell_plugin(opacity: number, right: number, top: number, heard: number)
    local parts = {}
    for_plugin = parts
    draw_icon(0, 0, heard)
    draw_text(0, 0)
    for_plugin = nil

    local text = table.concat(parts, "\n")
    local has_changed = text ~= told_parts
    told_parts = text
    vise.events.emit("lastfm.line", {
        opacity = opacity,
        right = right,
        top = top,
        pieces = if has_changed then parts else nil,
    })
end

local function hide()
    if told_parts then
        told_parts = nil
        vise.events.emit("lastfm.line", { opacity = 0 })
    end
end

-- Before the money is on the screen, because it takes a while.
local function load(): boolean
    if not art.picture then
        art.picture = Draw.picture("@/assets/hud.png")
        if art.picture then
            vise.events.emit("lastfm.draw_letters", {})
            Draw.begin_frame(0) -- the first one loads a picture of VISE's own
            Draw.end_frame()
        end
    end
    return art.picture ~= nil
end

-- The money is at the edge of the player's screen, and VISE takes every screen for a 16:9 one.
local function fit_screen()
    local width, height = Game.screen()
    if width and height then
        Draw.set_screen(width, height)
    end
end

local function opacity_after(elapsed: number, shown_for: number): number
    if elapsed < FADE_IN then
        return elapsed / FADE_IN
    end
    return math.clamp(1 - (elapsed - shown_for) / FADE_OUT, 0, 1)
end

-- The game hides its HUD in the pause menu and with the phone, but a line alone has nothing to go by.
local function is_hidden(): boolean
    local ok, paused = pcall(vise.native.call, "MISC::_GET_PAUSE_STATE_FLAGS", "->i32")
    return (ok and paused ~= 0) or GameState.is_phone_open()
end

local function is_arrow(native: string): boolean
    local ok, answer = pcall(vise.native.call, native, "i32,u32->b", 0, REVEAL_HUD)
    return ok and answer
end

-- Every frame, because a press only lasts one, even with the button held. PengVIn skips some, so the end of the press, in
-- the next frame, is a second chance to see one that was missed.
local function follow_arrow(elapsed: number)
    since_press += elapsed
    local is_pressed = is_arrow("PAD::IS_CONTROL_PRESSED")
    local was_missed = not was_pressed and is_arrow("PAD::IS_CONTROL_JUST_RELEASED")
    was_pressed = is_pressed
    if (is_pressed or was_missed) and not is_hidden() then -- there, it moves through the menus
        local opacity = if money.opacity > 0 then opacity_after(since_press, PRESSED_FOR) else 0
        since_press = FADE_IN * opacity -- a line that is showing doesn't blink
    end
    if since_press > ANSWER_WITHIN and money.opacity == 0 then -- money that comes later is not from this press
        since_press = math.huge
    end
end

local function pressed_opacity(): number
    return math.min(opacity_after(since_press, PRESSED_FOR), money.opacity / 100)
end

-- How strong the line is and where it goes, or nil.
local function place(): (number?, number, number)
    if goes_with_money and money.opacity == 0 then
        since_song = math.huge
    end
    local song_opacity = opacity_after(since_song, ALONE_FOR)
    if goes_with_money then
        song_opacity = math.min(song_opacity, money.opacity / 100)
    end
    if song_opacity > 0 and (not Settings.get("announce_songs") or is_hidden()) then
        song_opacity = 0
    end

    local opacity = math.max(pressed_opacity(), song_opacity) -- money that comes or goes moves a new song, without a blink
    if opacity == 0 then
        return nil, 0, 0
    elseif money.opacity > 0 then -- under the last line of it
        return opacity, money.right, money.top
    elseif money.home_right > 0 then
        return opacity, money.home_right, money.home_top
    end
    return nil, 0, 0
end

local function show(elapsed: number, state: any, is_app_open: boolean): boolean
    local song = state.song
    if state.account ~= "signed_in" or not song or not song.heard then
        return false
    end
    local key = `{song.artist}\n{song.title}`
    if key ~= song_shown then
        song_shown, since_song = key, FADE_IN * pressed_opacity() -- a line that is showing doesn't blink
        goes_with_money = money.opacity > 0 and since_press >= PRESSED_FOR + FADE_OUT
    end
    since_song += elapsed
    if is_app_open or not load() then
        return false
    end
    if not game_letters and waited < LETTERS_WITHIN then -- or they would change on the screen
        waited += elapsed
        since_song -= elapsed
        return false
    end
    local opacity, right, top = place()
    if not opacity then
        return false
    end
    if song.title ~= title then
        lay_out(song.title)
    end
    if money.plugin_draws then
        tell_plugin(opacity, right, top, song.heard)
        return true
    end

    fit_screen()
    Draw.begin_frame(elapsed)
    if Draw.backend() == "game" then
        Draw.set_alpha(opacity)
        draw_icon(right, top, song.heard)
        draw_text(right, top)
        Draw.set_alpha(1)
    end
    Draw.end_frame()
    return true
end

-- With the app open, it only keeps up with the songs: VISE has a single frame for each tick, and the app takes it.
function HudLine.step(elapsed: number, state: any, is_app_open: boolean)
    follow_arrow(elapsed)
    if not show(elapsed, state, is_app_open) then
        hide()
    end
end

return HudLine
