-- What the app shows on the phone, and what its rows do.

local Draw = require("ui_kit_draw")

local Language = require("@/language")
local Settings = require("@/settings")
local Text = require("@/text")

local RED = { 186, 0, 0, 1 }
local PINK = { 255, 110, 110, 1 }
local WHITE = { 255, 255, 255, 1 }
local GREY = { 170, 170, 176, 1 }
local LIGHT_GREY = { 208, 208, 214, 1 }
local DARK_GREY = { 90, 90, 96, 1 }
local BACKGROUND = { 18, 18, 20, 1 }
local ROW = { 36, 36, 40, 1 }
local SELECTED_ROW = { 62, 62, 68, 1 }

local HEADER_HEIGHT = 120
local GROUP_GAP = 14
local CARD_HEIGHT = 88
local CARD_SPACING = 100
local UPDATE_Y = 354 -- with an account. Without one, the cards are at the foot of the screen
local FOOT = 30

type Layout = { first_y: number, row_height: number, row_spacing: number, heading_height: number }
local ROOMY: Layout = { first_y = 360, row_height = 72, row_spacing = 80, heading_height = 42 }
local TIGHT: Layout = { first_y = 462, row_height = 64, row_spacing = 70, heading_height = 38 } -- with an update

local CONFIRM_TIME = 4 -- seconds to press again and sign out
local BROWSER_TIME = 8 -- seconds the browser may take to open
local SETTLE_TIME = 1 -- seconds without presses after the account comes or goes, because its button does something else

local SIGNED_IN_ROWS =
    { "car_radio", "headphones", "world_radios", "include_mods", "announce_songs", "notify", "account" }
local SIGNED_IN_UPDATE_ROWS = { "update", table.unpack(SIGNED_IN_ROWS) }
local SIGNED_OUT_ROWS = { "account" }
local SIGNED_OUT_UPDATE_ROWS = { "account", "update" }
local HEADINGS: { [string]: string } = { car_radio = "send", announce_songs = "alerts" } -- each over the row it names

-- Named after its title in the texts. The line below the title has the same name and "_hint".
local CARDS: { [string]: { icon: string, color: Draw.Color } } = {
    sign_in = { icon = "account", color = RED },
    approve_in_browser = { icon = "account", color = DARK_GREY },
    sign_in_failed = { icon = "failed", color = RED },
    update = { icon = "update", color = RED },
    update_opened = { icon = "update", color = DARK_GREY },
}

local account = "signed_out"
local is_signed_in = false
local rows = SIGNED_OUT_ROWS
local selected = "account"
local now = 0
local confirm_until = 0
local browser_until = 0
local download_until = 0 -- and 0 until the player asks for the update
local settled_at = 0

local Page = {}

local function read(state: any)
    account = state.account
    is_signed_in = account == "signed_in"
    if is_signed_in then
        rows = if state.has_update then SIGNED_IN_UPDATE_ROWS else SIGNED_IN_ROWS
    else
        rows = if state.has_update then SIGNED_OUT_UPDATE_ROWS else SIGNED_OUT_ROWS
    end
end

function Page.reset(state: any)
    read(state)
    selected = if is_signed_in then "car_radio" else "account"
    confirm_until = 0
    browser_until = 0
    download_until = 0
    settled_at = 0
end

-- Call it before the buttons. The same row stays selected when the account or an update moves the others, so a press
-- never lands on one the player hadn't picked.
function Page.update(elapsed: number, state: any)
    now += elapsed
    local account_before, was_signed_in = account, is_signed_in
    read(state)
    if account == "failed" and account_before ~= "failed" then
        browser_until = 0 -- nothing is going to open
    end
    if is_signed_in ~= was_signed_in then
        confirm_until = 0
        browser_until = 0
        settled_at = now + SETTLE_TIME
    end
    if not table.find(rows, selected) then
        selected = "account"
    end
end

function Page.move(by: number)
    local index = table.find(rows, selected) :: number
    selected = rows[math.clamp(index + by, 1, #rows)]
    confirm_until = 0
end

local function press_account()
    if not is_signed_in then
        if now >= browser_until then
            browser_until = now + BROWSER_TIME
            vise.events.emit("lastfm.press", { button = "sign_in" })
        end
    elseif now < confirm_until then
        confirm_until = 0
        vise.events.emit("lastfm.press", { button = "sign_out" })
    else
        confirm_until = now + CONFIRM_TIME
    end
end

local function press_update()
    if now >= download_until then
        download_until = now + BROWSER_TIME
        vise.events.emit("lastfm.press", { button = "download" })
    end
end

function Page.press()
    if selected == "update" then
        press_update()
    elseif selected ~= "account" then
        Settings.toggle(selected :: Settings.Name)
    elseif now >= settled_at then
        press_account()
    end
end

local function draw_header(state: any, width: number)
    Draw.rect(0, 0, width, HEADER_HEIGHT, RED)
    local logo = Draw.picture("@/assets/icon.png")
    if logo then
        Draw.image(logo, 40, 22, 76, 76)
    end
    Text.write("Last.fm", 134, 28, { size = 48, color = WHITE, room = 180 })
    if is_signed_in then
        Text.write(state.user, width - 40, 42, { size = 28, color = WHITE, room = 240, right_aligned = true })
    end
end

local function draw_song(state: any, width: number)
    local texts, song = Language.app(), state.song
    local room = width - 120
    if not song then
        Text.write(texts.silence, 60, 186, { size = 48, color = WHITE, room = room })
        local hint = if is_signed_in then texts.what_counts else texts.sign_in_to_send
        Text.write(hint, 60, 256, { size = 30, color = GREY, room = room })
        return
    end

    local is_long = Text.width(song.title, 48) > room
    Text.write(texts.now_playing, 60, 144, { size = 26, color = GREY, room = room })
    if is_long then
        Text.write(song.title, 60, 187, { size = 36, color = WHITE, room = room })
    else
        Text.write(song.title, 60, 180, { size = 48, color = WHITE, room = room })
    end
    Text.write(song.artist, 60, 248, { size = 32, color = GREY, room = room })

    local plays, color = texts.looking_up, GREY
    if not is_signed_in then
        plays = texts.sign_in_to_send
    elseif song.plays then
        plays, color = Language.app_plays(song.plays), PINK
    end
    Text.write(plays, 60, 292, { size = 32, color = color, room = room })
end

-- White pictures, with two pixels to a unit. Each is a single piece, while round_rect takes 7, and VISE only draws so
-- many in a frame.
local function draw_picture(name: string, x: number, y: number, width: number, height: number, color: Draw.Color)
    local picture = Draw.picture("@/assets/" .. name .. ".png")
    if picture then
        Draw.image(picture, x, y, width, height, color)
    end
end

local function draw_mark(y: number, height: number)
    Draw.rect(42, y + 18, 6, height - 36, PINK)
end

local function draw_card(name: string, y: number, is_selected: boolean, width: number)
    local texts, card = Language.app(), CARDS[name]
    draw_picture("card", 30, y, width - 60, CARD_HEIGHT, if is_selected then SELECTED_ROW else ROW)
    if is_selected then
        draw_mark(y, CARD_HEIGHT)
    end
    Draw.shape("circle", 62, y + 17, 54, 54, card.color)
    draw_picture(card.icon, 71, y + 26, 36, 36, WHITE)
    local room = width - 184
    Text.write(texts[name], 134, y + 7, { size = 32, color = WHITE, room = room })
    local color = if is_selected then LIGHT_GREY else GREY -- grey fades on the lighter card
    Text.write(texts[name .. "_hint"], 134, y + 46, { size = 26, color = color, room = room })
end

local function draw_update(y: number, width: number)
    draw_card(if download_until > 0 then "update_opened" else "update", y, selected == "update", width)
end

local function draw_sign_in(state: any, y: number, width: number)
    local card = "sign_in"
    if state.account == "waiting_for_approval" or now < browser_until then
        card = "approve_in_browser"
    elseif state.account == "failed" then
        card = "sign_in_failed"
    end
    draw_card(card, y, selected == "account", width)
end

local function draw_switch(name: string, y: number, layout: Layout, width: number)
    local is_on = Settings.get(name :: Settings.Name)
    local color = if is_on then RED else DARK_GREY
    local top = y + layout.row_height / 2 - 23
    draw_picture("switch", width - 141, top, 84, 46, color)
    Draw.shape("circle", if is_on then width - 98 else width - 136, top + 5, 36, 36, if is_on then WHITE else GREY)
end

local function draw_row(name: string, y: number, layout: Layout, width: number)
    local height = layout.row_height
    local color = if name == selected then SELECTED_ROW else ROW
    if layout == TIGHT then
        draw_picture("row", 30, y, width - 60, height, color)
    else
        Draw.round_rect(30, y, width - 60, height, 20, color)
    end
    if name == selected then
        draw_mark(y, height)
    end

    local texts = Language.app()
    local text, room = texts[name], width - 225
    if name == "account" then
        text, room = if now < confirm_until then texts.confirm_sign_out else texts.sign_out, width - 130
    else
        draw_switch(name, y, layout, width)
    end
    Text.write(text, 65, y + height / 2 - 20, { size = 34, color = WHITE, room = room })
end

local function draw_rows(layout: Layout, width: number)
    local y = layout.first_y
    for index, name in SIGNED_IN_ROWS do
        local heading = HEADINGS[name]
        if index > 1 and (heading or name == "account") then
            y += GROUP_GAP
        end
        if heading then
            Text.write(Language.app()[heading], 60, y, { size = 28, color = GREY, room = width - 120 })
            y += layout.heading_height
        end
        draw_row(name, y, layout, width)
        y += layout.row_spacing
    end
end

function Page.draw(state: any)
    local width, height = Draw.width(), Draw.height()
    Draw.rect(0, 0, width, height, BACKGROUND)
    draw_header(state, width)

    if is_signed_in then
        if state.has_update then
            draw_update(UPDATE_Y, width)
        end
        draw_rows(if state.has_update then TIGHT else ROOMY, width)
    else
        local last_y = height - FOOT - CARD_HEIGHT
        if state.has_update then
            draw_update(last_y, width)
        end
        draw_sign_in(state, if state.has_update then last_y - CARD_SPACING else last_y, width)
    end

    -- The last one, because VISE drops what doesn't fit in the frame: a long song loses letters, and never a button.
    draw_song(state, width)
end

return Page
