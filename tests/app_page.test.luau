-- The page of the app on the phone.
local T = require("vise_test")
local Draw = require("ui_kit_draw")
local Font = require("font")
local Language = require("language")
local Letters = require("letters")
local Page = require("app_page")
local Settings = require("settings")
local Text = require("text")

local MOST_PIECES = 360 -- VISE drops the rest of the frame without a word
local SMALLEST = 0.88 -- how much a text shrinks before it is cut
local SWITCHES = { "car_radio", "headphones", "world_radios", "include_mods", "announce_songs", "notify" }
local BUTTONS = { "send", "alerts", "me" } -- at home, each to its own screen
local LEVELS = { "all", "near", "beside" }
local LONG_NAME = string.rep("w", 15) -- the most letters Last.fm takes
local LONG_SONG = {
    artist = "TRAVIS SCOTT FT. PLAYBOI CARTI AND SOMEBODY ELSE",
    title = "Everything I Wanted Was Right There All Along (Extended)",
    plays = 9999,
    heard = 62,
}
local MAY_BE_CUT = {
    [LONG_NAME] = true,
    [LONG_SONG.artist] = true,
    [LONG_SONG.title] = true,
    ["Right There All Along (Extended)"] = true, -- its second line
}

local asked: { string } = {}
vise.events.on("lastfm.press", function(message: any)
    table.insert(asked, message.button)
end)

Draw.use("record")
Draw.set_screen(690, 1206) -- the phone's
Draw.picture = function(path: string): any
    return { key = "picture", name = string.match(path, "([%w_-]+)%.png$") }
end

type Written = {
    text: string,
    y: number,
    options: Text.Options,
    left: number, -- of its letters
    right: number,
    last_piece: number,
}
local written: { Written } = {}
local is_writing = false
local left_of_letters, right_of_letters = 0, 0
local write = Text.write
Text.write = function(text: string, x: number, y: number, options: Text.Options)
    is_writing = true
    left_of_letters, right_of_letters = math.huge, 0
    write(text, x, y, options)
    is_writing = false
    table.insert(written, {
        text = text,
        y = y,
        options = options,
        left = left_of_letters,
        right = right_of_letters,
        last_piece = Draw.count(),
    })
end

local shapes: { number } = {} -- the last piece of each circle and of each picture
local steps_lit = 0 -- in the login
local steps: { { center: number, bottom: number, red_until: number } } = {}
type Box = { x: number, y: number, width: number, height: number }
local circles: { Box } = {}
local clip: Draw.Rect? = nil
local set_clip = Draw.clip
Draw.clip = function(area)
    set_clip(area)
    clip = area
end
local shape = Draw.shape
Draw.shape = function(kind, x, y, width, height, color)
    shape(kind, x, y, width, height, color)
    table.insert(circles, { x = x, y = y, width = width, height = height })
    table.insert(shapes, Draw.count())
    if math.abs(x + width / 2 - 89) < 0.001 and width < 30 then
        local center, bottom = y + height / 2, y + height
        if #steps == 0 or math.abs(steps[#steps].center - center) > 1 then
            table.insert(steps, { center = center, bottom = bottom, red_until = y })
        end
        if color[1] == 186 then
            steps[#steps].red_until = if clip then math.min(clip[2] + clip[4], bottom) else bottom
            steps_lit += 1
        end
    end
end

local line = { all = 0, filled = 0, reached = 0 } -- the heights of the line of the login, and where the filled one ends
local progress: { [string]: Box } = {} -- the bar at home
local rect = Draw.rect
Draw.rect = function(x, y, width, height, color)
    rect(x, y, width, height, color)
    if x == 87 then
        line[if color[1] == 186 then "filled" else "all"] = height
        line.reached = y + height
    elseif x == 60 then
        progress[if color[1] == 208 then "filled" else "all"] = { x = x, y = y, width = width, height = height }
    end
end

local pictures: { [string]: number } = {} -- how many of each
local boxes: { [string]: Box } = {} -- where the first of each is
local parts: { [string]: Draw.Rect } = {} -- what was drawn of each, if not all of it
type Piece = { picture: string, x: number, y: number, width: number, height: number, alpha: number }
local alerts: { [string]: { Piece } } = {} -- what was drawn of each
local PICTURES_OF_ALERTS = {
    hud = "announce_songs",
    game_hud = "announce_songs",
    icon = "notify",
    font = "notify",
    game_notice = "notify",
}
local alpha = 1
local set_alpha = Draw.set_alpha
Draw.set_alpha = function(opacity: number)
    set_alpha(opacity)
    alpha = opacity
end
local image = Draw.image
Draw.image = function(picture: any, x, y, width, height, color, part)
    image(picture, x, y, width, height, color, part)
    local alert = PICTURES_OF_ALERTS[picture.name]
    if alert and not is_writing then
        alerts[alert] = alerts[alert] or {}
        local piece = { picture = picture.name, x = x, y = y, width = width, height = height, alpha = alpha }
        table.insert(alerts[alert], piece)
    end
    if is_writing then
        left_of_letters = math.min(left_of_letters, x)
        right_of_letters = math.max(right_of_letters, x + width)
    end
    if picture.name ~= "font" then
        boxes[picture.name] = boxes[picture.name] or { x = x, y = y, width = width, height = height }
        parts[picture.name] = part
        pictures[picture.name] = (pictures[picture.name] or 0) + 1
        table.insert(shapes, Draw.count())
    end
end

local function speak(tag: string)
    T.fake("LOCALIZATION::GET_CURRENT_LANGUAGE", "u32", vise.joaat(tag))
    Language.update()
end

local function account(name: string, song: any): any
    return { account = name, user = if name == "signed_in" then LONG_NAME else "", song = song }
end
local SIGNED_IN, SIGNED_OUT = account("signed_in"), account("signed_out")

local function with(state: any, field: string, value: any): any
    local copy = table.clone(state)
    copy[field] = value
    return copy
end

local function with_photo(state: any, photo: any): any
    return with(state, "photo", photo)
end

local function with_update(state: any): any
    return with(state, "has_update", true)
end

-- Seven frames of a quarter of a second, in two rows of four.
local MOVING_PHOTO = {
    large = { key = "0x1", name = "large", margin = 0.01 },
    small = { key = "0x2", name = "small", margin = 0.02 },
    frames = 7,
    every = 0.25,
    columns = 4,
    rows = 2,
}
local COVER = { key = "0x3", name = "album" }
local PHOTO = { large = { key = "0x1", name = "large" }, small = { key = "0x2", name = "small" } }

local function draw(state: any)
    T.wait(0) -- VISE stops a script that does too much in a tick
    written, shapes, pictures, parts, alerts = {}, {}, {}, {}, {}
    circles, boxes, progress = {}, {}, {}
    steps_lit, steps = 0, {}
    Draw.begin_frame(0)
    Page.draw(state)
    Draw.end_frame()
end

local function open(state: any)
    Page.reset(state)
    Page.update(60, state) -- whatever was waiting before is over
end

-- One of the screens, from its button at home.
local function open_screen(name: string, state: any)
    open(state)
    Page.move(table.find(BUTTONS, name) :: number - 1)
    Page.press()
end

local function find(text: string): Written?
    for _, line in written do
        if line.text == text then
            return line
        end
    end
    return nil
end

local function is_shown(text: string): boolean
    return find(text) ~= nil
end

local function press(): { string }
    asked = {}
    Page.press()
    T.wait(0)
    return asked
end

local function switches(): string
    local values = {}
    for _, name in SWITCHES do
        table.insert(values, tostring(Settings.get(name :: Settings.Name)))
    end
    return table.concat(values, " ")
end

-- What is on the screen, from its title.
local function shown_screen(state: any): string
    draw(state)
    local texts: any = Language.app()
    if is_shown(texts.sign_in) or is_shown(texts.sign_in_failed) or is_shown(texts.approve_in_browser) then
        return "login"
    elseif not pictures.back then
        return "home"
    end
    for _, name in BUTTONS do
        if is_shown(texts[name]) then
            return name
        end
    end
    return "nothing"
end

local function check_letters(text: string)
    for _, code in Text.to_codes(text) do
        for _, font in Font.fonts do
            if not font.glyphs[code] then
                T.fail(`the font has no letter for "{text}"`)
            end
        end
    end
end

local function check_page(state: any, what: string)
    draw(state)
    if Draw.count() > MOST_PIECES then
        T.fail(`{what} takes {Draw.count()} pieces`)
    end
    for _, line in written do
        check_letters(line.text)
        local width = Text.width(line.text, line.options.size) * SMALLEST
        if width > line.options.room and not MAY_BE_CUT[line.text] then
            T.fail(`{what} cuts "{line.text}"`)
        end
    end
end

-- Inside the screen of the preview, and one to a line.
local function check_alerts(state: any, what: string)
    check_page(state, what)
    local left, top, width, height = 46, 170, Draw.width() - 92, 296
    local bottom_of_song, top_of_notice = 0, math.huge
    for name, pieces in alerts do
        for _, piece in pieces do
            local is_inside = piece.x >= left
                and piece.x + piece.width <= left + width
                and piece.y >= top
                and piece.y + piece.height <= top + height
            if not is_inside then
                T.fail(`{what} has {name} out of the screen`)
            end
            if name == "notify" then
                top_of_notice = math.min(top_of_notice, piece.y)
            else
                bottom_of_song = math.max(bottom_of_song, piece.y + piece.height)
            end
        end
    end
    T.equal(alerts.announce_songs ~= nil and alerts.notify ~= nil, true)
    T.equal(bottom_of_song < top_of_notice, true)
end

T.test("everything fits, in every language, screen and state", function()
    for _, language in Language.all do
        speak(language.tags[1])
        local tag = language.tags[1]
        for _, song in { LONG_SONG, with(LONG_SONG, "plays", nil), with(LONG_SONG, "plays", 0), with(LONG_SONG, "plays", 1), false } do
            for _, name in { "signed_out", "waiting_for_approval", "failed" } do
                local state = account(name, song or nil)
                open(state)
                check_page(state, `{tag} {name}`)
                state = with_update(state)
                open(state)
                check_page(state, `{tag} {name} with an update`)
                Page.move(1)
                Page.press() -- the card asks to go on in the browser
                check_page(state, `{tag} {name} downloading`)
            end

            local state = account("signed_in", song or nil)
            local covered = with(state, "song", if song then with(song, "cover", COVER) else nil)
            for _, shown in
                { state, covered, with_photo(state, PHOTO), with_photo(state, MOVING_PHOTO), with_update(state) }
            do
                open(shown)
                check_page(shown, `{tag} home`)
            end
            Page.move(-1)
            Page.press()
            check_page(with_update(state), `{tag} home downloading`)
        end

        for _, level in LEVELS do
            Settings.set_world_level(level :: any)
            open_screen("send", SIGNED_IN)
            check_page(SIGNED_IN, `{tag} send {level}`)
        end
        Settings.set_world_level("all")
        for _, song in { LONG_SONG, false } do
            local state = account("signed_in", song or nil)
            open_screen("alerts", state)
            check_alerts(state, `{tag} alerts`)
        end
        local sample = string.gsub(Language.app().sample_song, " ", "")
        T.equal(#alerts.announce_songs, 2 + 2 * #Text.to_codes(sample)) -- all of it
        open_screen("me", SIGNED_IN)
        check_page(SIGNED_IN, `{tag} me`)
        Page.press()
        check_page(SIGNED_IN, `{tag} signing out`)
    end
    speak("en")
end)

T.test("whatever is on, home has room to say it", function()
    local before = {}
    for _, name in SWITCHES do
        before[name] = Settings.get(name :: Settings.Name)
    end
    for _, language in Language.all do
        speak(language.tags[1])
        for mask = 0, 7 do
            for bit, name in { "car_radio", "headphones", "world_radios" } do
                vise.storage.set(name, bit32.extract(mask, bit - 1) == 1)
            end
            vise.storage.set("announce_songs", bit32.extract(mask, 0) == 1)
            vise.storage.set("notify", bit32.extract(mask, 1) == 1)
            open(SIGNED_IN)
            check_page(SIGNED_IN, `{language.tags[1]} home with {mask}`)
        end
    end
    speak("en")
    for name, value in before do
        vise.storage.set(name, value)
    end
end)

T.test("home says what is on, starting with a capital", function()
    open(SIGNED_IN)
    draw(SIGNED_IN)
    T.equal(is_shown("Car, headphones and radios nearby"), true)
    T.equal(is_shown("At the start and on scrobble"), true)
    Settings.toggle("car_radio")
    Settings.toggle("world_radios")
    Settings.toggle("announce_songs")
    Settings.toggle("notify")
    draw(SIGNED_IN)
    T.equal(is_shown("Headphones"), true)
    T.equal(is_shown("Everything's off"), true)

    local texts: any = Language.app()
    local short = texts.short.headphones
    local words = { ["écouteurs"] = "Écouteurs", ["наушники"] = "Наушники", ["радио"] = "Радио", phone = "Phone" }
    for word, capital in words do
        texts.short.headphones = word
        draw(SIGNED_IN)
        T.equal(is_shown(capital), true)
    end
    texts.short.headphones = short
    Settings.toggle("car_radio")
    Settings.toggle("world_radios")
    Settings.toggle("announce_songs")
    Settings.toggle("notify")
end)

T.test("a song too long for the frame never takes a button with it", function()
    local thin = string.rep("i", 62)
    local song = { artist = thin, title = thin, plays = 9999, heard = 50 }
    local name = string.rep("i", 15)
    local texts: any = Language.app()
    local buttons = {
        signed_in = { "last.fm", name, texts.send, texts.alerts, texts.me },
        signed_out = { texts.about_lastfm, texts.about_scrobble, texts.sign_in, texts.about_app },
    }
    local function check(account_state: string, has_update: boolean)
        local state = with(with(account(account_state, song), "user", name), "has_update", has_update)
        open(state)
        draw(state)
        local whole = table.clone(buttons[account_state])
        local last_button = whole[#whole]
        if has_update then
            table.insert(whole, texts.update)
            table.insert(whole, texts.update_hint)
        end
        for _, last_piece in shapes do
            T.equal(last_piece <= MOST_PIECES, true)
        end
        for _, text in whole do
            local line = find(text)
            if not line or line.last_piece > MOST_PIECES then
                T.fail(`"{text}" is not all there`)
            end
        end
        T.equal((find(thin) :: Written).last_piece > (find(last_button) :: Written).last_piece, true) -- the song goes last
    end
    for account_state in buttons do
        check(account_state, false)
        check(account_state, true)
    end
end)

T.test("each button at home opens its screen, and going back selects it", function()
    for index, name in BUTTONS do
        for _, state in { SIGNED_IN, with_update(SIGNED_IN) } do
            open(state)
            Page.move(index - 1)
            T.equal(shown_screen(state), "home")
            T.equal(#press(), 0)
            T.equal(shown_screen(state), name)
            T.equal(Page.back(), true)
            T.equal(shown_screen(state), "home")
            press() -- the same button
            T.equal(shown_screen(state), name)
        end
    end
end)

T.test("going back from home or from the login closes the app", function()
    for _, state in { SIGNED_IN, SIGNED_OUT, account("failed"), account("waiting_for_approval") } do
        open(state)
        T.equal(Page.back(), false)
    end
end)

T.test("the app always opens at home", function()
    open_screen("alerts", SIGNED_IN)
    open(SIGNED_IN)
    T.equal(shown_screen(SIGNED_IN), "home")
    press()
    T.equal(shown_screen(SIGNED_IN), "send")
end)

T.test("each switch changes its own setting", function()
    local screens = { send = { "car_radio", "headphones", "world_radios" }, alerts = { "announce_songs", "notify" } }
    for screen, names in screens do
        open_screen(screen, SIGNED_IN)
        for _, name in names do
            local before = switches()
            local value = Settings.get(name :: Settings.Name)
            press()
            T.equal(Settings.get(name :: Settings.Name), not value)
            press()
            T.equal(switches(), before)
            Page.move(1)
        end
    end
    open_screen("send", SIGNED_IN)
    Page.move(#SWITCHES)
    press()
    T.equal(Settings.get("include_mods"), true)
    press()
    T.equal(Settings.get("include_mods"), false)
end)

T.test("the levels go left and right to the ends, and a press goes around", function()
    local before = switches()
    open_screen("send", SIGNED_IN)
    Page.move(3)
    for _, step in { { -1, "all" }, { 1, "near" }, { 1, "beside" }, { 1, "beside" }, { -1, "near" }, { -1, "all" } } do
        Page.slide(step[1] :: number)
        T.equal(Settings.world_level(), step[2])
    end
    for _, level in { "near", "beside", "all" } do
        T.equal(#press(), 0)
        T.equal(Settings.world_level(), level)
        draw(SIGNED_IN)
        local texts: any = Language.app()
        T.equal(is_shown(texts.level_hints[table.find(LEVELS, level) :: number]), true)
    end
    T.equal(switches(), before)
end)

T.test("left and right do nothing anywhere else", function()
    local before = switches()
    local function slide_both(state: any)
        local screen = shown_screen(state)
        for _, by in { -1, 1, 1 } do
            Page.slide(by)
        end
        T.equal(shown_screen(state), screen)
    end
    open(SIGNED_OUT)
    slide_both(SIGNED_OUT)
    open(with_update(SIGNED_IN))
    Page.move(-1) -- to the first row, the update
    for _ = 1, 4 do
        slide_both(with_update(SIGNED_IN))
        Page.move(1)
    end
    for _, name in BUTTONS do
        open_screen(name, SIGNED_IN)
        for row = 1, 5 do
            if name ~= "send" or row ~= 4 then
                slide_both(SIGNED_IN)
            end
            Page.move(1)
        end
    end
    T.equal(switches(), before)
    T.equal(Settings.world_level(), "all")
end)

T.test("the levels are only there while the radios nearby count", function()
    open_screen("send", SIGNED_IN)
    draw(SIGNED_IN)
    T.equal(is_shown("Next to you"), true)
    T.equal(pictures.levels, 1)
    Page.move(2)
    press()
    draw(SIGNED_IN)
    T.equal(Settings.get("world_radios"), false)
    T.equal(is_shown("Next to you"), false)
    T.equal(pictures.levels, nil)

    Page.move(1) -- straight to the stations of mods
    press()
    T.equal(Settings.get("include_mods"), true)
    T.equal(Settings.world_level(), "all")
    press()
    Page.move(-1)
    press()
    T.equal(Settings.get("world_radios"), true)
end)

T.test("the photo is in the header, in the button and in the account, and a person where there is none", function()
    local state = with_photo(SIGNED_IN, PHOTO)
    open(state)
    draw(state)
    T.equal(pictures.small, 2)
    T.equal(parts.small, nil) -- all of it
    T.equal(pictures.account, nil)
    open_screen("me", state)
    draw(state)
    T.equal(pictures.large, 1)
    T.equal(parts.large, nil)
    T.equal(pictures.account, nil)

    draw(SIGNED_IN) -- the photo may go at any time
    T.equal(pictures.large, nil)
    T.equal(pictures.account, 1)
    open(SIGNED_IN)
    draw(SIGNED_IN)
    T.equal(pictures.account, 2)
    T.equal(is_shown("Account"), true)
end)

T.test("a photo that moves shows each frame in its time, and starts again", function()
    local state = with_photo(SIGNED_IN, MOVING_PHOTO)
    for _, place in { { "home", "small", 2 }, { "me", "large", 1 } } do
        local screen, size, count = place[1] :: string, place[2] :: string, place[3] :: number
        if screen == "home" then
            open(state)
        else
            open_screen(screen, state)
        end
        local margin = (MOVING_PHOTO :: any)[size].margin

        local function shown(): number
            draw(state)
            T.equal(pictures[size], count)
            local part = parts[size]
            local column, row = part[1] * 4 - margin, part[2] * 2 - margin
            T.near(column, math.round(column))
            T.near(row, math.round(row))
            T.near(part[3] * 4, column + 1 - margin)
            T.near(part[4] * 2, row + 1 - margin)
            return math.round(row) * 4 + math.round(column)
        end

        local first = shown()
        while shown() == first do
            Page.update(0.01, state)
        end
        Page.update(0.05, state) -- away from where one frame ends and the next starts
        first = shown()
        for step = 1, 16 do
            Page.update(0.125, state)
            T.equal(shown(), (first + step - 1) % 7) -- hasn't changed yet
            Page.update(0.125, state)
            T.equal(shown(), (first + step) % 7)
        end
        Page.update(0.25 * 7 * 1000 + 0.75, state) -- a long time later
        T.equal(shown(), (first + 16 + 3) % 7)
    end
end)

T.test("a photo that moves takes as many pieces as one that doesn't", function()
    for _, name in { "home", "me" } do
        local counts = {}
        for _, photo in { PHOTO, MOVING_PHOTO } do
            local state = with_photo(account("signed_in", LONG_SONG), photo)
            open(state)
            if name ~= "home" then
                open_screen(name, state)
            end
            draw(state)
            table.insert(counts, Draw.count())
        end
        T.equal(counts[1], counts[2])
        T.equal(counts[1] <= MOST_PIECES, true)
    end
end)

T.test("the bar at home follows the song, between its texts and the buttons", function()
    for _, heard in { 0, 62, 100 } do
        local state = account("signed_in", with(LONG_SONG, "heard", heard))
        open(state)
        draw(state)
        local all, filled = progress.all, progress.filled
        T.near(filled.width / all.width, heard / 100, 0.001)
        T.equal(filled.x == all.x and filled.y == all.y and filled.height == all.height, true)
        local plays = find(Language.app_plays(LONG_SONG.plays)) :: Written
        T.equal(all.y >= plays.y + plays.options.size, true)
        T.equal(all.y + all.height < boxes["plate-112"].y, true)
    end

    local too_short = account("signed_in", with(LONG_SONG, "heard", nil)) -- it never counts
    open(too_short)
    draw(too_short)
    T.equal(progress.all, nil)
end)

T.test("the cover shows when it comes, and goes with its song", function()
    local song = { artist = "Lana Del Rey", title = "Crazy For You", plays = 51, heard = 62 }
    local covered = account("signed_in", with(song, "cover", COVER))
    open(account("signed_in", song))
    draw(account("signed_in", song))
    T.equal(pictures.album, nil)
    local place, title_y = boxes.cover, (find(song.title) :: Written).y

    Page.update(1, covered)
    draw(covered)
    T.equal(pictures.album, 1)
    T.equal(parts.album, nil) -- all of it
    T.equal(pictures.cover, nil)
    for _, side in { "x", "y", "width", "height" } do
        T.equal((boxes.album :: any)[side], (place :: any)[side]) -- nothing moves
    end
    T.equal((find(song.title) :: Written).y, title_y)

    for _, state in { account("signed_in", with(song, "title", "Break Free")), SIGNED_IN } do
        Page.update(1, state)
        draw(state)
        T.equal(pictures.album, nil)
    end
end)

T.test("without a cover, the disc of the song is in the middle of its place", function()
    for _, state in { account("signed_in", LONG_SONG), with_update(account("signed_in", LONG_SONG)) } do
        open(state)
        draw(state)
        local cover, disc = boxes.cover, circles[#circles]
        T.equal(pictures.cover, 1)
        T.near(disc.x + disc.width / 2, cover.x + cover.width / 2, 0.001)
        T.near(disc.y + disc.height / 2, cover.y + cover.height / 2, 0.001)
        T.equal(disc.width < cover.width and disc.width > cover.width / 3, true)
    end
end)

T.test("nothing at home is over anything else, in any language, with or without an update", function()
    local short = { artist = "Lana Del Rey", title = "Crazy For You", plays = 51, heard = 62 }
    local russian = {
        artist = "Очень Длинное Имя Группы и Все Её Друзья",
        title = "Название очень длинной песни про дорогу домой и дождь",
        heard = 62,
    }
    local function check(state: any, what: string): number
        open(state)
        draw(state)
        local song, y = state.song, 120 -- below the header
        local function below(top: number, height: number, name: string)
            if top < y then
                T.fail(`{what} has {name} over what is above it`)
            end
            y = top + height
        end

        local cover = boxes[if song.cover then "album" else "cover"]
        T.equal(cover.width, cover.height)
        T.near(cover.x + cover.width / 2, Draw.width() / 2, 0.001)
        below(cover.y, cover.height, "the cover")
        local first = 0
        for index, line in written do
            if string.sub(song.title, 1, #line.text) == line.text then
                first = index
            end
        end
        for index = first, #written do -- the song goes last
            local line = written[index]
            below(line.y, line.options.size, `"{line.text}"`)
            if line.left < 48 or line.right > Draw.width() - 48 then
                T.fail(`{what} has "{line.text}" out of its place`)
            end
        end
        below(progress.all.y, progress.all.height, "the bar")
        below(boxes["plate-112"].y, 0, "a button")
        return cover.width
    end

    for _, language in Language.all do
        speak(language.tags[1])
        for _, song in { short, LONG_SONG, russian } do
            for _, cover in { COVER, false } do
                local state = account("signed_in", with(song, "cover", cover or nil))
                local what = `{language.tags[1]} "{song.title}"`
                local side = check(state, what)
                local smaller = check(with_update(state), what .. " with an update")
                T.equal(smaller < side and smaller > 100, true)
            end
        end
    end
    speak("en")
end)

T.test("without an account there is only the login", function()
    open(SIGNED_OUT)
    draw(SIGNED_OUT)
    for _, text in { "Connect last.fm", "This app", "here in Leonida", "Nothing playing" } do
        T.equal(is_shown(text), true)
    end
    for _, text in { "Sign out", "Car radio", "On-screen alerts", "Account", "New update available" } do
        T.equal(is_shown(text), false)
    end
    T.equal(is_shown("Only what's on in Scrobble counts"), false)

    local before = switches()
    for _ = 1, #SWITCHES do
        Page.move(1)
    end
    T.equal(press()[1], "sign_in")
    T.equal(switches(), before)
end)

T.test("the line of the login follows the song until it counts", function()
    local function check(state: any, heard: number, steps: number)
        draw(state)
        T.near(line.filled / line.all, heard, 0.001)
        T.equal(steps_lit, steps)
    end

    local song = { artist = "Lana Del Rey", title = "Crazy For You" }
    for _, step in { { 0, 0 }, { 45, 1 }, { 60, 2 }, { 100, 3 } } do
        local state = account("signed_out", with(song, "heard", step[1]))
        open(state)
        check(state, step[1] / 100, step[2])
    end

    Page.update(0.1, SIGNED_OUT) -- the song is over, and the line goes back little by little
    check(SIGNED_OUT, 0.7, 2)
    Page.update(60, SIGNED_OUT)
    check(SIGNED_OUT, 0, 0)

    local too_short = account("signed_out", song) -- it never counts
    open(too_short)
    check(too_short, 0, 0)
end)

T.test("each step of the login fills with the line, as it goes through", function()
    local seen = { empty = 0, filling = 0, full = 0 }
    for heard = 0, 100 do
        local state = account("signed_out", { artist = "Lana Del Rey", title = "Crazy For You", heard = heard })
        open(state)
        draw(state)
        T.equal(#steps, 3)
        T.equal(clip, nil) -- or it would cut what comes next
        for _, step in steps do
            local top = 2 * step.center - step.bottom
            T.near(step.red_until, math.clamp(line.reached, top, step.bottom), 0.001)
            local name = if step.red_until <= top then "empty" elseif step.red_until < step.bottom then "filling" else "full"
            seen[name] += 1
            if name ~= "filling" then
                T.near(step.bottom - top, if name == "full" then 28 else 20, 0.001)
            end
        end
    end
    for _, times in seen do
        T.equal(times > 0, true)
    end
end)

T.test("a long title takes up to two lines in the login", function()
    local one_word = string.rep("w", 60)
    for title, lines in
        {
            ["Crazy For You"] = { "Crazy For You" },
            ["Everything I Wanted Was"] = { "Everything I Wanted Was" }, -- it fits when it is smaller
            ["Things Can Only Get Better"] = { "Things Can Only Get", "Better" },
            [LONG_SONG.title] = { "Everything I Wanted Was", "Right There All Along (Extended)" },
            [one_word] = { one_word },
        }
    do
        local state = account("signed_out", { artist = "Lana Del Rey", title = title })
        open(state)
        draw(state)
        for _, text in lines do
            if not is_shown(text) then
                T.fail(`the login doesn't show "{text}"`)
            end
        end
        T.equal((find(lines[1]) :: Written).options.size, if title == "Crazy For You" then 48 else 38)
    end
end)

T.test("the login says how it is going", function()
    local waiting = account("waiting_for_approval")
    open(waiting)
    draw(waiting)
    T.equal(is_shown("Approve it on your computer"), true)
    T.equal(is_shown("Tap again to reopen it"), true)
    T.equal(press()[1], "sign_in")

    local failed = account("failed")
    open(failed)
    draw(failed)
    T.equal(is_shown("That didn't work"), true)
    T.equal(is_shown("Tap to try again"), true)
    T.equal(pictures.failed, 1)
end)

T.test("a login that fails says so at once, and can be tried again", function()
    open(SIGNED_OUT)
    T.equal(press()[1], "sign_in")
    draw(SIGNED_OUT)
    T.equal(is_shown("Approve it on your computer"), true)

    local failed = account("failed")
    Page.update(1, failed)
    draw(failed)
    T.equal(is_shown("That didn't work"), true)
    T.equal(press()[1], "sign_in")
    Page.update(1, failed) -- the last answer, until there is another
    T.equal(#press(), 0)
end)

T.test("a sign-in that failed with the app closed can be tried again at once", function()
    open(SIGNED_OUT)
    T.equal(press()[1], "sign_in")
    T.equal(#press(), 0) -- the browser is on its way

    local failed = account("failed")
    Page.reset(failed)
    Page.update(0.1, failed)
    T.equal(press()[1], "sign_in")
end)

T.test("connecting goes home, and a press too many changes nothing", function()
    for _, state in { SIGNED_IN, with_update(SIGNED_IN) } do
        local before = switches()
        open(SIGNED_OUT)
        press()
        Page.update(0.1, state) -- approved in the browser
        T.equal(#press(), 0)
        T.equal(shown_screen(state), "home")
        Page.update(2, state)
        T.equal(#press(), 0)
        T.equal(shown_screen(state), "send")
        T.equal(switches(), before)
    end
end)

T.test("signing out takes two presses and goes to the login, where a third doesn't open the browser", function()
    local before = switches()
    open_screen("me", SIGNED_IN)
    T.equal(#press(), 0)
    draw(SIGNED_IN)
    T.equal(is_shown("Tap again to sign out"), true)
    T.equal(press()[1], "sign_out")
    Page.update(0.1, SIGNED_OUT)
    T.equal(shown_screen(SIGNED_OUT), "login")
    T.equal(#press(), 0)
    T.equal(switches(), before)
    Page.update(2, SIGNED_OUT)
    T.equal(press()[1], "sign_in")
end)

T.test("leaving the account, moving or waiting forgets the first press to sign out", function()
    local ways = {
        function()
            Page.back()
            Page.press()
        end,
        function()
            Page.move(1)
        end,
        function()
            Page.update(5, SIGNED_IN)
        end,
    }
    for _, forget in ways do
        open_screen("me", SIGNED_IN)
        T.equal(#press(), 0)
        forget()
        T.equal(shown_screen(SIGNED_IN), "me")
        T.equal(#press(), 0)
        T.equal(press()[1], "sign_out")
    end
end)

T.test("losing the account goes to the login, and a press on its way doesn't open the browser", function()
    local before = switches()
    for _, name in { "signed_out", "failed" } do
        for _, state in { account(name), with_update(account(name)) } do
            for _, screen in BUTTONS do
                open_screen(screen, SIGNED_IN)
                Page.move(1)
                Page.update(0.1, state)
                T.equal(shown_screen(state), "login")
                T.equal(Page.back(), false)
                T.equal(#press(), 0)
                Page.update(2, state)
                T.equal(press()[1], "sign_in")
            end
        end
    end
    T.equal(switches(), before)
end)

T.test("the update opens the browser once at a time, and says what to do next until the app closes", function()
    for _, signed_in in { true, false } do
        local state = with_update(if signed_in then SIGNED_IN else SIGNED_OUT)
        open(state)
        draw(state)
        T.equal(is_shown("New update available"), true)
        Page.move(if signed_in then -1 else 1)
        T.equal(press()[1], "download")
        draw(state)
        T.equal(is_shown("Continue on your computer"), true)
        T.equal(is_shown("Close the game to install it"), true)
        T.equal(is_shown("New update available"), false)

        Page.update(7, state)
        T.equal(#press(), 0)
        Page.update(2, state)
        T.equal(press()[1], "download")
    end
end)

T.test("an update that arrives changes neither the row nor what its press does", function()
    for index, name in BUTTONS do
        open(SIGNED_IN)
        Page.move(index - 1)
        Page.update(0.1, with_update(SIGNED_IN))
        T.equal(#press(), 0)
        T.equal(shown_screen(with_update(SIGNED_IN)), name)
    end

    open_screen("send", SIGNED_IN)
    Page.move(1)
    Page.update(0.1, with_update(SIGNED_IN))
    press()
    T.equal(Settings.get("headphones"), false)
    press()

    open_screen("me", SIGNED_IN)
    press()
    Page.update(0.1, with_update(SIGNED_IN))
    T.equal(press()[1], "sign_out")

    open(SIGNED_OUT)
    Page.update(0.1, with_update(SIGNED_OUT))
    T.equal(press()[1], "sign_in")
end)

T.test("the update stays selected when the account comes and goes", function()
    open(with_update(SIGNED_OUT))
    Page.move(1)
    Page.update(0.1, with_update(SIGNED_IN))
    T.equal(press()[1], "download")
    open(with_update(SIGNED_IN))
    Page.move(-1)
    Page.update(0.1, with_update(SIGNED_OUT))
    T.equal(press()[1], "download")
end)

local SONG = { artist = "Lana Del Rey", title = "Crazy For You", heard = 62 }

T.test("an alert of the preview fades with its switch, in its place", function()
    local state = account("signed_in", SONG)
    open_screen("alerts", state)
    draw(state)
    local whole = alerts
    local function check(name: string, opacity: number)
        draw(state)
        for other, pieces in whole do
            local expected = if other == name then opacity else 1
            local drawn = alerts[other] or {}
            T.equal(#drawn, if expected > 0 then #pieces else 0)
            for index, piece in drawn do
                T.near(piece.alpha, expected, 0.001)
                T.equal(piece.x, pieces[index].x)
            end
        end
        T.equal(alpha, 1)
    end
    for index, name in { "announce_songs", "notify" } do
        Page.move(index - 1)
        press()
        check(name, 1)
        Page.update(0.1, state)
        check(name, 0.6)
        Page.update(0.2, state)
        check(name, 0)
        press()
        Page.update(0.1, state)
        check(name, 0.4)
        Page.update(0.2, state)
        check(name, 1)
    end
end)

T.test("going through the switches leaves the preview as it is", function()
    local state = account("signed_in", SONG)
    open_screen("alerts", state)
    draw(state)
    local before = alerts
    for _, by in { 1, -1 } do
        Page.move(by)
        Page.update(0.05, state)
        draw(state)
        for name, pieces in before do
            T.equal(#alerts[name], #pieces)
            T.equal(alerts[name][1].x, pieces[1].x)
            T.equal(alerts[name][1].alpha, 1)
        end
    end
end)

T.test("the preview says what plays, and a sample when nothing does", function()
    local function count(song: any): (number, number)
        local state = account("signed_in", song)
        open_screen("alerts", state)
        draw(state)
        return #alerts.announce_songs, #alerts.notify
    end
    local song, notice = count(SONG)
    T.equal(song, 3 + 2 * #"CrazyForYou") -- the icon, and each letter with its outline
    T.equal(notice, 1 + #"+LanaDelRey-CrazyForYou")
    song, notice = count(nil)
    T.equal(song, 2 + 2 * #"Songtitle") -- nothing was heard of it
    T.equal(notice, 1 + #"+2scrobbles")
end)

T.test("a song too long for the preview never takes a switch with it", function()
    local thin = string.rep("i", 200)
    local state = account("signed_in", { artist = thin, title = thin, heard = 50 })
    open_screen("alerts", state)
    check_alerts(state, "a thin song")
    local texts: any = Language.app()
    for _, text in { texts.alerts, texts.announce_songs, texts.notify, texts.notify_hint } do
        T.equal((find(text) :: Written).last_piece < MOST_PIECES - 200, true)
    end
end)

T.test("a preview that fails leaves the size of the HUD alone", function()
    local ok, problem = pcall(Letters.resize, 0.5, function()
        T.equal(Letters.scale, 0.25)
        error("no picture", 0)
    end)
    T.equal(ok, false)
    T.equal(problem, "no picture")
    T.equal(Letters.scale, 0.5)
end)

T.test("the preview takes the game's letters when they come, and ours for the ones it lacks", function()
    local state = account("signed_in", { artist = "A", title = "AЯ", heard = 50 })
    local function pictures_of(name: string): string
        local names = {}
        for _, piece in alerts[name] do
            table.insert(names, piece.picture)
        end
        return table.concat(names, " ")
    end
    open_screen("alerts", state)
    draw(state)
    T.equal(pictures_of("announce_songs"), "hud hud hud hud hud hud hud")
    T.equal(pictures_of("notify"), "icon font font font font font")
    local ours = alerts.notify
    local icon, capital = ours[1], ours[3]
    local off_center = capital.y + capital.height / 2 - icon.y - icon.height / 2
    T.equal(math.abs(off_center) < 2, true)

    local function letters(name: string, outline: number, left: number): any
        return {
            picture = { key = name, name = name },
            width = 2048,
            height = 512,
            outline = outline,
            letters = { `65 0 0 34 50 {left} -42 34` },
        }
    end
    vise.events.emit("lastfm.letters", letters("game_hud", 256, 0))
    vise.events.emit("lastfm.notice_letters", letters("game_notice", 0, 0))
    draw(state)
    T.equal(pictures_of("announce_songs"), "hud hud hud game_hud hud game_hud hud")
    T.equal(pictures_of("notify"), "icon font game_notice font game_notice font")
    T.equal(alerts.notify[6].x, ours[6].x) -- the end stays in its place
    T.equal(alerts.notify[6].height, ours[6].height)
    for _, letter in { alerts.announce_songs[4], alerts.notify[3] } do -- half of what they are on the HUD
        T.near(letter.width, 34 / 4, 0.001)
        T.near(letter.height, 50 / 4, 0.001)
    end
    T.near(alerts.notify[1].width, 31 / 2, 0.001)
    T.equal(Letters.scale, 0.5) -- and the HUD's stay as they were

    local before = alerts.notify[3].x
    vise.events.emit("lastfm.notice_letters", letters("game_notice", 0, 8))
    draw(state)
    T.equal(math.abs(alerts.notify[3].x - before - 2) < 0.01, true)

    -- Where the plugin draws the line on the HUD, VISE doesn't have its letters.
    vise.events.emit("lastfm.money", { opacity = 0, home_right = 0, home_top = 0, plugin_draws = true })
    draw(state)
    T.equal(pictures_of("announce_songs"), "hud hud hud hud hud hud hud")
    T.equal(alerts.notify[3].picture, "game_notice")
end)
