-- What the app shows on the phone, and what its buttons do. There is a home, with a button to each of the other
-- screens. Without an account there is only the login.

local Draw = require("ui_kit_draw")

local Language = require("@/language")
local Settings = require("@/settings")
local Text = require("@/text")

local RED = { 186, 0, 0, 1 }
local LOGO_RED = { 208, 35, 43, 1 }
local PINK = { 255, 110, 110, 1 }
local WHITE = { 255, 255, 255, 1 }
local GREY = { 170, 170, 176, 1 }
local LIGHT_GREY = { 208, 208, 214, 1 }
local DARK_GREY = { 90, 90, 96, 1 }
local BACKGROUND = { 18, 18, 20, 1 }
local ROW = { 36, 36, 40, 1 }
local SELECTED_ROW = { 62, 62, 68, 1 }

local HEADER_HEIGHT = 120
local BUTTONS_Y, BUTTON_HEIGHT, BUTTON_SPACING = 408, 112, 126 -- at home
local ROWS_Y, ROW_HEIGHT, ROW_GAP = 154, 104, 12 -- in the other screens
local LEVELS_HEIGHT = 142 -- what the radios nearby grow while they count
local SIGN_OUT_Y, SIGN_OUT_HEIGHT = 520, 84
local CARD_HEIGHT, CARD_SPACING, FOOT = 88, 100, 30 -- in the login, at the foot of the screen
local LINE_X = 89 -- the middle of the line that goes from the song to the login
local LOGIN_SONG_Y, STEP_HEIGHT = 156, 128

local CONFIRM_TIME = 4 -- seconds to press again and sign out
local BROWSER_TIME = 8 -- seconds the browser may take to open
local LINE_SPEED = 3 -- how much of what is left the line of the login goes in a second, so it never jumps
local SETTLE_TIME = 1 -- seconds without presses after the account comes or goes, because the button under them changes

-- The rows of each screen. The screens are named like the button that opens them, and like their title in the texts.
local SCREENS: { [string]: { string } } = {
    home = { "send", "alerts", "me" },
    send = { "car_radio", "headphones", "world_radios", "world_level", "include_mods" },
    alerts = { "announce_songs", "notify" },
    me = { "account" },
}
local LEVELS: { Settings.WorldLevel } = { "all", "near", "beside" } -- in the order of their texts
local BUTTON_ICONS: { [string]: string } = { send = "waves", alerts = "bell", me = "account" }
local STEPS = { "about_lastfm", "about_scrobble", "about_app" } -- what the app is about, on the way to the login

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
local has_update = false
local screen = "home"
local came_from = "send" -- the button at home that opened the screen
local selected = "account"
local now = 0
local confirm_until = 0
local browser_until = 0
local download_until = 0 -- and 0 until the player asks for the update
local settled_at = 0
local filled = 0 -- how much of the line of the login, where 1 is all of it

local Page = {}

local function read(state: any)
    account = state.account
    is_signed_in = account == "signed_in"
    has_update = state.has_update == true
end

local function list_rows(): { string }
    if not is_signed_in then
        return if has_update then { "account", "update" } else { "account" }
    end

    local rows = table.clone(SCREENS[screen])
    if screen == "home" and has_update then
        table.insert(rows, 1, "update")
    elseif screen == "send" and not Settings.get("world_radios") then
        table.remove(rows, table.find(rows, "world_level"))
    end
    return rows
end

local function first_row(): string
    return if is_signed_in then SCREENS[screen][1] else "account" -- never the update, which nobody asked for
end

local function go(to: string, row: string?)
    screen = to
    selected = row or first_row()
    confirm_until = 0
end

function Page.reset(state: any)
    read(state)
    go("home")
    browser_until = 0
    download_until = 0
    settled_at = 0
    filled = 0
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
        screen = "home"
        confirm_until = 0
        browser_until = 0
        settled_at = now + SETTLE_TIME
    end
    if not table.find(list_rows(), selected) then
        selected = first_row()
    end

    local heard = if state.song and state.song.heard then state.song.heard / 100 else 0
    filled += (heard - filled) * math.min(elapsed * LINE_SPEED, 1)
end

function Page.move(by: number)
    local rows = list_rows()
    local index = table.find(rows, selected) :: number
    selected = rows[math.clamp(index + by, 1, #rows)]
    confirm_until = 0
end

local function level_index(): number
    return table.find(LEVELS, Settings.world_level()) :: number
end

-- To the left or to the right. Only the levels have sides.
function Page.slide(by: number)
    if selected == "world_level" then
        Settings.set_world_level(LEVELS[math.clamp(level_index() + by, 1, #LEVELS)])
    end
end

-- Returns false when there is nowhere to go back to.
function Page.back(): boolean
    if screen == "home" then
        return false
    end
    go("home", came_from)
    return true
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
    elseif now < settled_at then
        return
    elseif selected == "account" then
        press_account()
    elseif screen == "home" then
        came_from = selected
        go(selected)
    elseif selected == "world_level" then
        Settings.set_world_level(LEVELS[level_index() % #LEVELS + 1])
    else
        Settings.toggle(selected :: Settings.Name)
    end
end

-- White pictures, with two pixels to a unit. Each is a single piece, while round_rect takes 7, and VISE only draws so
-- many in a frame.
local function draw_picture(name: string, x: number, y: number, width: number, height: number, color: Draw.Color)
    local picture = Draw.picture("@/assets/" .. name .. ".png")
    if picture then
        Draw.image(picture, x, y, width, height, color)
    end
end

-- There is a picture for each height, or the corners would stretch.
local function draw_plate(y: number, height: number, is_selected: boolean, width: number)
    draw_picture("plate-" .. height, 30, y, width - 60, height, if is_selected then SELECTED_ROW else ROW)
end

local function draw_disc(icon: string, x: number, y: number, size: number, icon_size: number, color: Draw.Color)
    local edge = (size - icon_size) / 2
    Draw.shape("circle", x, y, size, size, color)
    draw_picture(icon, x + edge, y + edge, icon_size, icon_size, WHITE)
end

-- One that moves has all of its frames in the same picture, in rows, and each has a margin that stays out.
local function draw_photo(photo: any, size: string, x: number, y: number, side: number)
    local picture, part = photo[size], nil
    if photo.frames then
        local frame = now // photo.every % photo.frames
        local column, row, margin = frame % photo.columns, frame // photo.columns, picture.margin
        part = {
            (column + margin) / photo.columns,
            (row + margin) / photo.rows,
            (column + 1 - margin) / photo.columns,
            (row + 1 - margin) / photo.rows,
        }
    end
    Draw.image(picture, x, y, side, side, nil, part)
end

local function hint_color(is_selected: boolean): Draw.Color
    return if is_selected then LIGHT_GREY else GREY -- grey fades on the lighter plate
end

local function write_centered(text: string, center: number, y: number, options: Text.Options)
    local width = math.min(Text.width(text, options.size), options.room)
    Text.write(text, center - width / 2, y, options)
end

local function draw_home_header(state: any, width: number)
    Draw.rect(0, 0, width, HEADER_HEIGHT, RED)
    local logo = Draw.picture("@/assets/icon.png")
    if logo then
        Draw.image(logo, 40, 22, 76, 76)
    end
    Text.write("last.fm", 134, 28, { size = 48, color = WHITE, room = 180 })
    if not is_signed_in then
        return
    end
    if state.photo then
        draw_photo(state.photo, "small", width - 116, 22, 76)
    else
        draw_disc("account", width - 116, 22, 76, 44, LOGO_RED)
    end
end

local function draw_header(width: number)
    Draw.rect(0, 0, width, HEADER_HEIGHT, RED)
    draw_picture("back", 34, 40, 40, 40, WHITE)
    Text.write(Language.app()[screen], 92, 33, { size = 42, color = WHITE, room = width - 130 })
end

local function draw_song(state: any, width: number)
    local texts, song = Language.app(), state.song
    local room = width - 120
    if not song then
        Text.write(texts.silence, 60, 186, { size = 48, color = WHITE, room = room })
        Text.write(texts.what_counts, 60, 256, { size = 30, color = GREY, room = room })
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
    if song.plays then
        plays, color = Language.app_plays(song.plays), PINK
    end
    Text.write(plays, 60, 292, { size = 32, color = color, room = room })
end

local function draw_progress(heard: number, width: number)
    local room = width - 120
    Draw.rect(60, 350, room, 6, DARK_GREY)
    Draw.rect(60, 350, room * heard / 100, 6, PINK)
end

-- By hand, because string.upper only knows the letters of English. These are the accented and the Cyrillic ones.
local function capitalize(text: string): string
    local first, second = string.byte(text, 1, 2)
    if first == 0xC3 and second >= 0xA0 or first == 0xD0 and second >= 0xB0 then
        return string.char(first, second - 0x20) .. string.sub(text, 3)
    elseif first == 0xD1 and second <= 0x8F then
        return string.char(0xD0, second + 0x20) .. string.sub(text, 3)
    end
    return string.upper(string.sub(text, 1, 1)) .. string.sub(text, 2)
end

local function list_what_is_on(name: string): string
    local texts = Language.app()
    local on = {}
    for _, row in SCREENS[name] do
        if texts.short[row] and Settings.get(row :: Settings.Name) then
            table.insert(on, texts.short[row])
        end
    end
    if #on == 0 then
        return texts.all_off
    end
    local last = table.remove(on) :: string
    return capitalize(if #on == 0 then last else table.concat(on, ", ") .. texts.last .. last)
end

local function update_card(): string
    return if download_until > 0 then "update_opened" else "update"
end

local function draw_button(name: string, y: number, state: any, width: number)
    local texts, is_selected = Language.app(), name == selected
    local title, hint, icon, color, room = texts[name], nil, BUTTON_ICONS[name], RED, width - 256
    if name == "update" then
        local card = update_card()
        title, hint, room = texts[card], texts[card .. "_hint"], width - 206
        icon, color = CARDS[card].icon, CARDS[card].color
    elseif name == "me" then
        hint = state.user
    else
        hint = list_what_is_on(name)
    end

    draw_plate(y, BUTTON_HEIGHT, is_selected, width)
    if name == "me" and state.photo then
        draw_photo(state.photo, "small", 62, y + 26, 60)
    else
        draw_disc(icon, 62, y + 26, 60, 36, color)
    end
    if name ~= "update" then -- it opens no screen
        draw_picture("chevron", width - 90, y + 40, 32, 32, hint_color(is_selected))
    end
    Text.write(title, 146, y + 16, { size = 34, color = WHITE, room = room })
    Text.write(hint, 146, y + 60, { size = 26, color = hint_color(is_selected), room = room })
end

local function draw_home(state: any, width: number)
    draw_home_header(state, width)
    for index, name in list_rows() do
        draw_button(name, BUTTONS_Y + (index - 1) * BUTTON_SPACING, state, width)
    end
    if state.song and state.song.heard then
        draw_progress(state.song.heard, width)
    end
    -- The last one, because VISE drops what doesn't fit in the frame: a long song loses letters, and never a button.
    draw_song(state, width)
end

local function draw_card(name: string, y: number, is_selected: boolean, width: number)
    local texts, card = Language.app(), CARDS[name]
    local hint, room = texts[name .. "_hint"], width - 184
    draw_plate(y, CARD_HEIGHT, is_selected, width)
    draw_disc(card.icon, 62, y + 17, 54, 36, card.color)
    Text.write(texts[name], 134, if hint then y + 7 else y + 25, { size = 32, color = WHITE, room = room })
    if hint then
        Text.write(hint, 134, y + 46, { size = 26, color = hint_color(is_selected), room = room })
    end
end

local function draw_sign_in(y: number, width: number)
    local card = "sign_in"
    if account == "waiting_for_approval" or now < browser_until then
        card = "approve_in_browser"
    elseif account == "failed" then
        card = "sign_in_failed"
    end
    draw_card(card, y, selected == "account", width)
end

-- The title in up to two lines, broken between words, and their size.
local function split_title(title: string, room: number): ({ string }, number)
    if Text.width(title, 48) <= room then
        return { title }, 48
    end

    local words = string.split(title, " ")
    local count = 1
    while count < #words and Text.width(table.concat(words, " ", 1, count + 1), 38) <= room do
        count += 1
    end
    local lines = { table.concat(words, " ", 1, count) }
    if count < #words then
        table.insert(lines, table.concat(words, " ", count + 1))
    end
    return lines, 38
end

-- Four bars that move while a song plays.
local function draw_song_disc(y: number, is_playing: boolean)
    Draw.shape("circle", LINE_X - 30, y, 60, 60, if is_playing then RED else DARK_GREY)
    for index = 1, 4 do
        local height = 5
        if is_playing then
            height = 28 * (0.3 + 0.7 * math.abs(math.sin(now * (1.9 + index * 0.6) + index * index)))
        end
        Draw.rect(LINE_X - 21 + index * 7.5, if is_playing then y + 44 - height else y + 28, 4.5, height, WHITE)
    end
end

-- Where the line of the login starts.
local function draw_login_song(song: any, title: { string }, size: number, width: number)
    local texts, room, y = Language.app(), width - 184, LOGIN_SONG_Y
    draw_song_disc(y + 18, song ~= nil)
    if not song then
        Text.write(texts.silence, 134, y + 22, { size = 48, color = WHITE, room = room })
        return
    end

    Text.write(texts.now_playing, 134, y - 4, { size = 26, color = GREY, room = room })
    for index, line in title do
        Text.write(line, 134, y + 8 + index * 46 - size / 2, { size = size, color = WHITE, room = room })
    end
    Text.write(song.artist, 134, y + 52 + #title * 40, { size = 32, color = GREY, room = room })
end

-- The texts below the title come in lines, because nothing here wraps them.
local function draw_step(name: string, y: number, width: number)
    local texts, room = Language.app(), width - 174
    Text.write(texts[name], 134, y, { size = 38, color = WHITE, room = room })
    for index, line in string.split(texts[name .. "_hint"], "\n") do
        Text.write(line, 134, y + 2 + index * 42, { size = 33, color = LIGHT_GREY, room = room })
    end
end

-- The line fills while the song plays, lights the steps on its way and gets to the button when the song counts, because
-- what is heard before there is an account goes to the first one that signs in.
local function draw_login(state: any, width: number, height: number)
    draw_home_header(state, width)
    local bottom = height - FOOT - CARD_HEIGHT
    if has_update then
        draw_card(update_card(), bottom, selected == "update", width)
        bottom -= CARD_SPACING
    end
    draw_sign_in(bottom, width)

    local top = LOGIN_SONG_Y + 78
    local reached = top + (bottom - top) * filled
    Draw.rect(LINE_X - 2, top, 4, bottom - top, DARK_GREY)
    Draw.rect(LINE_X - 2, top, 4, reached - top, RED)

    local title, size_of_title = {}, 0
    local below_song = LOGIN_SONG_Y + 82
    if state.song then
        title, size_of_title = split_title(state.song.title, width - 184)
        below_song = LOGIN_SONG_Y + 92 + #title * 40
    end
    local gap = (bottom - below_song - STEP_HEIGHT * #STEPS) / (#STEPS + 1)
    for index, name in STEPS do
        local y = below_song + gap * index + STEP_HEIGHT * (index - 1)
        local lit = math.clamp((reached - y - 23) / 30 + 0.5, 0, 1)
        local size = 20 + 8 * lit
        Draw.shape("circle", LINE_X - size / 2, y + 23 - size / 2, size, size, if lit > 0 then RED else GREY)
        draw_step(name, y, width)
    end
    draw_login_song(state.song, title, size_of_title, width) -- the last one, as at home
end

local function draw_switch(is_on: boolean, y: number, width: number)
    draw_picture("switch", width - 141, y, 84, 46, if is_on then RED else DARK_GREY)
    Draw.shape("circle", if is_on then width - 98 else width - 136, y + 5, 36, 36, if is_on then WHITE else GREY)
end

local function draw_levels(y: number, width: number)
    local texts, is_selected = Language.app(), selected == "world_level"
    local picked = level_index()
    if is_selected then
        draw_plate(y, LEVELS_HEIGHT, true, width)
    end
    local hint = { size = 26, color = hint_color(is_selected), room = width - 130 }
    Text.write(texts.level_hints[picked], 65, y + 14, hint)

    local room = width - 122
    local each = room / #LEVELS
    draw_picture("levels", 65, y + 58, room, 62, BACKGROUND)
    draw_picture("level", 70 + each * (picked - 1), y + 63, each - 10, 52, RED)
    for index, text in texts.levels do
        local color = if index == picked then WHITE else GREY
        write_centered(text, 65 + each * (index - 0.5), y + 72, { size = 28, color = color, room = each - 16 })
    end
end

-- Returns where the next one goes.
local function draw_row(name: string, y: number, width: number): number
    local texts, is_on, is_selected = Language.app(), Settings.get(name :: Settings.Name), name == selected
    local has_levels = name == "world_radios" and is_on
    local height = if has_levels then ROW_HEIGHT + LEVELS_HEIGHT else ROW_HEIGHT
    if has_levels then
        draw_plate(y, height, false, width)
    end
    if is_selected or not has_levels then
        draw_plate(y, ROW_HEIGHT, is_selected, width)
    end
    draw_switch(is_on, y + 29, width)
    local room = width - 225
    Text.write(texts[name], 65, y + 12, { size = 34, color = WHITE, room = room })
    Text.write(texts[name .. "_hint"], 65, y + 55, { size = 26, color = hint_color(is_selected), room = room })
    if has_levels then
        draw_levels(y + ROW_HEIGHT, width)
    end
    return y + height + ROW_GAP
end

local function draw_switches(width: number)
    local y = ROWS_Y
    for _, name in SCREENS[screen] do
        if name ~= "world_level" then -- it is drawn with the radios it is about
            y = draw_row(name, y, width)
        end
    end
end

local function draw_account(state: any, width: number)
    local texts, center = Language.app(), width / 2
    if state.photo then
        draw_photo(state.photo, "large", center - 78, 184, 156)
    else
        draw_disc("account", center - 78, 184, 156, 88, RED)
    end
    write_centered(state.user, center, 366, { size = 48, color = WHITE, room = 570 })
    write_centered(texts.connected, center, 430, { size = 28, color = GREY, room = 570 })
    draw_plate(SIGN_OUT_Y, SIGN_OUT_HEIGHT, true, width)
    local text = if now < confirm_until then texts.confirm_sign_out else texts.sign_out
    Text.write(text, 65, SIGN_OUT_Y + 22, { size = 34, color = WHITE, room = width - 130 })
end

function Page.draw(state: any)
    local width, height = Draw.width(), Draw.height()
    Draw.rect(0, 0, width, height, BACKGROUND)
    if screen ~= "home" then
        draw_header(width)
        if screen == "me" then
            draw_account(state, width)
        else
            draw_switches(width)
        end
        return
    end

    if is_signed_in then
        draw_home(state, width)
    else
        draw_login(state, width, height)
    end
end

return Page
