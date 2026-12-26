-- The page of the app on the phone.
local T = require("vise_test")
local Draw = require("ui_kit_draw")
local Font = require("font")
local Language = require("language")
local Page = require("app_page")
local Settings = require("settings")
local Text = require("text")

local MOST_PIECES = 360 -- VISE drops the rest of the frame without a word
local SMALLEST = 0.88 -- how much a text shrinks before it is cut
local SWITCHES = { "car_radio", "headphones", "world_radios", "include_mods", "announce_songs", "notify" }
local LONG_NAME = string.rep("w", 15) -- the most letters Last.fm takes
local LONG_SONG = {
    artist = "TRAVIS SCOTT FT. PLAYBOI CARTI AND SOMEBODY ELSE",
    title = "Everything I Wanted Was Right There All Along (Extended)",
    plays = 9999,
}
local MAY_BE_CUT = { [LONG_NAME] = true, [LONG_SONG.artist] = true, [LONG_SONG.title] = true }

local asked: { string } = {}
vise.events.on("lastfm.press", function(message: any)
    table.insert(asked, message.button)
end)

Draw.use("record")
Draw.set_screen(690, 1206) -- the phone's
Draw.picture = function(path: string): any
    return { key = "picture", name = string.match(path, "([%w_]+)%.png$") }
end

type Written = { text: string, x: number, y: number, options: Text.Options, last_piece: number }
local written: { Written } = {}
local write = Text.write
Text.write = function(text: string, x: number, y: number, options: Text.Options)
    write(text, x, y, options)
    table.insert(written, { text = text, x = x, y = y, options = options, last_piece = Draw.count() })
end

local shapes: { number } = {} -- the last piece of each row, of each part of a switch and of each picture
for _, name in { "round_rect", "shape" } do
    local original = (Draw :: any)[name];
    (Draw :: any)[name] = function(...)
        original(...)
        table.insert(shapes, Draw.count())
    end
end

local pictures: { [string]: boolean } = {}
local image = Draw.image
Draw.image = function(picture: any, ...)
    image(picture, ...)
    if picture.name ~= "font" then
        pictures[picture.name] = true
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

local function with_update(state: any): any
    local copy = table.clone(state)
    copy.has_update = true
    return copy
end

local function draw(state: any)
    written, shapes, pictures = {}, {}, {}
    Draw.begin_frame(0)
    Page.draw(state)
    Draw.end_frame()
end

local function open(state: any)
    Page.reset(state)
    Page.update(60, state) -- whatever was waiting before is over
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

local function is_above(first: string, second: string): boolean
    return (find(first) :: Written).y < (find(second) :: Written).y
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
    T.wait(0) -- VISE stops a script that does too much in a tick
end

T.test("everything fits, in every language and state", function()
    for _, language in Language.all do
        speak(language.tags[1])
        for _, name in { "signed_in", "signed_out", "waiting_for_approval", "failed" } do
            for _, song in { LONG_SONG, false } do
                local state = account(name, song or nil)
                for _, shown in { state, with_update(state) } do
                    open(shown)
                    check_page(shown, `{language.tags[1]} {name}`)
                    Page.move(-#SWITCHES)
                    Page.move(if name == "signed_in" then 0 else 1)
                    if shown.has_update then
                        Page.press() -- the card asks to go on in the browser
                        check_page(shown, `{language.tags[1]} {name} downloading`)
                    end
                    if name == "signed_in" then
                        Page.move(#SWITCHES + 1)
                        Page.press() -- and the last row to press again
                        check_page(shown, `{language.tags[1]} {name} signing out`)
                    end
                end
            end
        end
    end
    speak("en")
end)

T.test("a song too long for the frame never takes a button with it", function()
    local thin = string.rep("i", 62)
    local state = account("signed_in", { artist = thin, title = thin, plays = 9999 })
    state.user = string.rep("i", 15)
    local texts = Language.app()
    local whole = { "Last.fm", state.user, texts.send, texts.alerts, texts.confirm_sign_out }
    for _, name in SWITCHES do
        table.insert(whole, texts[name])
    end
    for _, shown in { state, with_update(state) } do
        open(shown)
        Page.move(#SWITCHES)
        Page.press()
        draw(shown)
        T.equal(Draw.count() > MOST_PIECES, true) -- or this proves nothing

        -- The logo, the row of each button, and a body and a knob for each switch. The card of the update has a circle
        -- and an icon.
        T.equal(#shapes, 1 + #SWITCHES + 1 + #SWITCHES * 2 + if shown.has_update then 3 else 0)
        for _, last_piece in shapes do
            T.equal(last_piece <= MOST_PIECES, true)
        end
        if shown.has_update then
            table.insert(whole, texts.update)
            table.insert(whole, texts.update_hint)
        end
        for _, text in whole do
            local line = find(text)
            if not line or line.last_piece > MOST_PIECES then
                T.fail(`"{text}" is not all there`)
            end
        end
    end
end)

T.test("a long name doesn't reach the title", function()
    open(SIGNED_IN)
    draw(SIGNED_IN)
    local title, name = find("Last.fm") :: Written, find(LONG_NAME) :: Written
    T.equal(name.x - name.options.room > title.x + Text.width(title.text, title.options.size), true)
end)

T.test("without an account there is only the login", function()
    open(SIGNED_OUT)
    draw(SIGNED_OUT)
    T.equal(is_shown("Connect account"), true)
    T.equal(is_shown("Sign in with your PC's browser"), true)
    T.equal(pictures.account, true)
    for _, text in { "Sign out", "Send to Last.fm", "Car radio", "On-screen alerts", "New update available" } do
        T.equal(is_shown(text), false)
    end

    local before = switches()
    for _ = 1, #SWITCHES do
        Page.move(1)
    end
    T.equal(press()[1], "sign_in")
    T.equal(switches(), before)
end)

T.test("without an account or a song, it says what to connect for", function()
    open(SIGNED_OUT)
    draw(SIGNED_OUT)
    T.equal(is_shown("Nothing playing"), true)
    T.equal(is_shown("Connect to send your songs"), true)
    T.equal(is_shown("Only what's on below counts"), false)
    open(SIGNED_IN)
    draw(SIGNED_IN)
    T.equal(is_shown("Only what's on below counts"), true)
end)

T.test("the login says how it is going", function()
    local waiting = account("waiting_for_approval")
    open(waiting)
    draw(waiting)
    T.equal(is_shown("Approve it in your PC's browser"), true)
    T.equal(is_shown("Press again to reopen it"), true)
    T.equal(pictures.account, true)
    T.equal(press()[1], "sign_in")

    local failed = account("failed")
    open(failed)
    draw(failed)
    T.equal(is_shown("That didn't work"), true)
    T.equal(is_shown("Press to try again"), true)
    T.equal(pictures.failed, true)
end)

T.test("a login that fails says so at once, and can be tried again", function()
    open(SIGNED_OUT)
    T.equal(press()[1], "sign_in")
    draw(SIGNED_OUT)
    T.equal(is_shown("Approve it in your PC's browser"), true)

    local failed = account("failed")
    Page.update(1, failed)
    draw(failed)
    T.equal(is_shown("That didn't work"), true)
    T.equal(press()[1], "sign_in")
    Page.update(1, failed) -- the last answer, until there is another
    T.equal(#press(), 0)
end)

T.test("moving away from the last row forgets the first press to sign out", function()
    open(SIGNED_IN)
    Page.move(#SWITCHES)
    T.equal(#press(), 0)
    Page.move(-1)
    Page.move(1)
    T.equal(#press(), 0)
    T.equal(press()[1], "sign_out")
end)

T.test("signing out comes last", function()
    open(SIGNED_IN)
    draw(SIGNED_IN)
    T.equal(is_above("When it goes to Last.fm", "Sign out"), true)
    T.equal(is_shown("Connect account"), false)
    T.equal(is_shown("New update available"), false)
    T.equal(pictures.row, nil)
end)

T.test("an update is below the login, and above the switches with an account", function()
    local signed_out, signed_in = with_update(SIGNED_OUT), with_update(SIGNED_IN)
    open(signed_out)
    draw(signed_out)
    T.equal(is_above("Connect account", "New update available"), true)
    T.equal(pictures.update, true)
    T.equal(press()[1], "sign_in") -- the login is the one selected
    Page.move(1)
    T.equal(press()[1], "download")

    open(signed_in)
    draw(signed_in)
    T.equal(is_above("New update available", "Send to Last.fm"), true)
    T.equal(pictures.row, true)
    local before = Settings.get("car_radio")
    T.equal(#press(), 0) -- the first switch is the one selected
    T.equal(Settings.get("car_radio"), not before)
    press()
    Page.move(-1)
    T.equal(press()[1], "download")
end)

T.test("the update opens the browser once at a time, and says what to do next until the app closes", function()
    local state = with_update(SIGNED_IN)
    open(state)
    Page.move(-1)
    T.equal(press()[1], "download")
    draw(state)
    T.equal(is_shown("Continue in your PC's browser"), true)
    T.equal(is_shown("Close the game to install it"), true)
    T.equal(is_shown("New update available"), false)

    Page.update(7, state)
    T.equal(#press(), 0)
    Page.update(2, state)
    T.equal(press()[1], "download")
    Page.update(60, with_update(SIGNED_OUT))
    draw(with_update(SIGNED_OUT))
    T.equal(is_shown("Continue in your PC's browser"), true)

    open(state)
    draw(state)
    T.equal(is_shown("New update available"), true)
end)

T.test("each switch changes its own setting", function()
    open(SIGNED_IN)
    for _, name in SWITCHES do
        local before = Settings.get(name :: Settings.Name)
        press()
        T.equal(Settings.get(name :: Settings.Name), not before)
        press()
        T.equal(Settings.get(name :: Settings.Name), before)
        Page.move(1)
    end
end)

T.test("a press too many after connecting changes nothing", function()
    local before = switches()
    open(SIGNED_OUT)
    press()
    Page.update(0.1, SIGNED_IN) -- approved in the browser
    T.equal(#press(), 0)
    T.equal(#press(), 0)
    Page.update(2, SIGNED_IN)
    T.equal(#press(), 0) -- only asks to press again
    draw(SIGNED_IN)
    T.equal(is_shown("Press again to sign out"), true)
    T.equal(switches(), before)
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

T.test("signing out takes two presses, and a third doesn't open the browser", function()
    local before = switches()
    open(SIGNED_IN)
    Page.move(#SWITCHES)
    T.equal(#press(), 0)
    T.equal(press()[1], "sign_out")
    Page.update(0.1, SIGNED_OUT)
    T.equal(#press(), 0)
    T.equal(switches(), before)
    Page.update(2, SIGNED_OUT)
    T.equal(press()[1], "sign_in")
end)

T.test("losing the account selects the login, and a press on its way doesn't open the browser", function()
    local before = switches()
    for _, name in { "signed_out", "failed" } do
        for _, state in { account(name), with_update(account(name)) } do
            open(SIGNED_IN)
            Page.move(2)
            Page.update(0.1, state)
            T.equal(#press(), 0)
            Page.update(2, state)
            T.equal(press()[1], "sign_in")
        end
    end
    T.equal(switches(), before)
end)

T.test("an update that arrives changes neither the row nor what its press does", function()
    open(SIGNED_IN)
    Page.move(1)
    Page.update(0.1, with_update(SIGNED_IN))
    local before = Settings.get("headphones")
    T.equal(#press(), 0)
    T.equal(Settings.get("headphones"), not before)
    press()

    open(SIGNED_IN)
    Page.move(#SWITCHES)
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
