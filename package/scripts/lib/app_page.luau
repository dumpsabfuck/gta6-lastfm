-- What the app shows on the phone, and what its rows do.

local Draw = require("ui_kit_draw")

local Language = require("@/language")
local Settings = require("@/settings")
local Text = require("@/text")

local RED = { 186, 0, 0, 1 }
local PINK = { 255, 110, 110, 1 }
local WHITE = { 255, 255, 255, 1 }
local GREY = { 170, 170, 176, 1 }
local DARK_GREY = { 90, 90, 96, 1 }
local BACKGROUND = { 18, 18, 20, 1 }
local ROW = { 36, 36, 40, 1 }
local SELECTED_ROW = { 62, 62, 68, 1 }

local ROW_HEIGHT = 72
local ROW_SPACING = 80
local FIRST_ROW_Y = 466
local GROUP_GAP = 16 -- between what to scrobble and the rest

local CONFIRM_TIME = 4 -- seconds to press again and sign out
local BROWSER_TIME = 8 -- seconds the browser may take to open

local ROWS = { "car_radio", "headphones", "world_radios", "include_mods", "notify", "account" }
local SCROBBLE_ROWS = 4 -- the first ones, under "Scrobble songs"

local selected = 1
local now = 0
local confirm_until = 0
local browser_until = 0

local Page = {}

function Page.reset()
    selected = 1
    confirm_until = 0
end

function Page.move(by: number)
    selected = math.clamp(selected + by, 1, #ROWS)
    confirm_until = 0
end

local function press_account(state: any)
    if state.account ~= "signed_in" then
        if now >= browser_until then
            browser_until = now + BROWSER_TIME
            vise.events.emit("lastfm.sign_in", {})
        end
    elseif now < confirm_until then
        confirm_until = 0
        vise.events.emit("lastfm.sign_out", {})
    else
        confirm_until = now + CONFIRM_TIME
    end
end

function Page.press(state: any)
    local row = ROWS[selected]
    if row == "account" then
        press_account(state)
    else
        Settings.toggle(row :: Settings.Name)
    end
end

local function draw_header(width: number)
    Draw.rect(0, 0, width, 150, RED)
    local logo = Draw.picture("@/assets/icon.png")
    if logo then
        Draw.image(logo, 40, 30, 90, 90)
    end
    Text.write("Last.fm", 150, 42, { size = 56, color = WHITE, room = width - 210 })
end

local function draw_song(state: any, width: number)
    local texts, song = Language.app(), state.song
    local room = width - 120
    if not song then
        Text.write(texts.silence, 60, 235, { size = 48, color = WHITE, room = room })
        local tip = if Settings.hears_nothing() then texts.nothing_on else texts.how_to_listen
        Text.write(tip, 60, 310, { size = 30, color = GREY, room = room })
        return
    end

    local is_long = Text.width(song.title, 48) > room
    Text.write(texts.now_playing, 60, 190, { size = 26, color = GREY, room = room })
    if is_long then
        Text.write(song.title, 60, 242, { size = 36, color = WHITE, room = room })
    else
        Text.write(song.title, 60, 235, { size = 48, color = WHITE, room = room })
    end
    Text.write(song.artist, 60, 310, { size = 32, color = GREY, room = room })

    local plays = if state.account ~= "signed_in" then texts.sign_in_to_see
        elseif song.plays then Language.app_plays(song.plays)
        else texts.looking_up
    Text.write(plays, 60, 360, { size = 32, color = if song.plays then PINK else GREY, room = room })
end

local function draw_row(index: number, width: number): number
    local y = FIRST_ROW_Y + (index - 1) * ROW_SPACING + if index > SCROBBLE_ROWS then GROUP_GAP else 0
    Draw.round_rect(30, y, width - 60, ROW_HEIGHT, 20, if index == selected then SELECTED_ROW else ROW)
    if index == selected then
        Draw.round_rect(42, y + 18, 7, ROW_HEIGHT - 36, 3, RED)
    end
    return y
end

local function draw_switch(index: number, width: number)
    local name = ROWS[index]
    local is_on = Settings.get(name :: Settings.Name)
    local y = draw_row(index, width)
    Text.write(Language.app()[name], 65, y + 16, { size = 34, color = WHITE, room = width - 240 })
    Draw.round_rect(width - 141, y + 13, 84, 46, 23, if is_on then RED else DARK_GREY)
    Draw.round_rect(if is_on then width - 98 else width - 136, y + 18, 36, 36, 18, WHITE)
end

local function account_text(state: any): string
    local texts = Language.app()
    if state.account == "signed_in" then
        return if now < confirm_until then texts.confirm_sign_out else texts.account .. ": " .. state.user
    elseif state.account == "waiting_for_approval" or now < browser_until then
        return texts.approve_in_browser
    end
    return if state.account == "failed" then texts.sign_in_failed else texts.sign_in
end

local function draw_account(state: any, width: number)
    local y = draw_row(#ROWS, width)
    Text.write(account_text(state), 65, y + 16, { size = 34, color = WHITE, room = width - 130 })
end

function Page.draw(elapsed: number, state: any)
    now += elapsed
    local width = Draw.width()
    Draw.rect(0, 0, width, Draw.height(), BACKGROUND)
    draw_header(width)
    draw_song(state, width)
    Text.write(Language.app().scrobble, 60, 420, { size = 28, color = GREY, room = width - 120 })
    for index = 1, #ROWS - 1 do
        draw_switch(index, width)
    end
    draw_account(state, width)
    if state.sent > 0 then
        local sent = string.format(Language.app().sent, state.sent)
        Text.write(sent, width / 2, 982, { size = 28, color = GREY, room = width - 120, centered = true })
    end
end

return Page
