-- The song on the HUD, under the money.
local T = require("vise_test")
local Draw = require("ui_kit_draw")
local HudLine = require("hud_line")

local PIECES_OF_ICON = 3 -- the disc, the progress and the logo

local asked = 0
vise.events.on("lastfm.draw_letters", function()
    asked += 1
end)

local drawn: { any } = {}
Draw.picture = function(): any
    return { key = "roboto", name = "roboto" }
end
Draw.backend = function(): string?
    return "game"
end
Draw.image = function(picture: any, x: number, y: number, width: number, _: number, color: any)
    table.insert(drawn, { picture = picture.key, x = x, y = y, width = width, color = color })
end

local function step(title: string?, heard: number?, account: string?, elapsed: number?, is_app_open: boolean?): { any }
    drawn = {}
    local song = if title then { artist = "Someone", title = title, heard = heard } else nil
    HudLine.step(elapsed or 0.1, { account = account or "signed_in", song = song }, is_app_open == true)
    return drawn
end

-- A new song shows alone for a while: this lets that pass.
local function heard_for_long(title: string)
    step(title, 50)
    step(title, 50, nil, 60)
end

local function show_money(opacity: number, is_full: boolean?, is_choosing: boolean?)
    vise.events.emit("lastfm.money", {
        opacity = opacity,
        right = 3000,
        top = 100,
        is_choosing = is_choosing == true,
        is_full = is_full ~= false,
        home_right = 3000,
        home_top = 20,
    })
    T.wait(0)
end

T.test("nothing shows without a song or an account", function()
    show_money(100)
    T.equal(#step(nil), 0)
    T.equal(#step("AB", nil), 0)
    T.equal(#step("AB", 50, "signed_out"), 0)
end)

T.test("a new song shows alone for a while, where the bank goes", function()
    show_money(0)
    local pieces = step("New", 50)
    T.equal(#pieces > 0, true)
    T.equal(pieces[1].y < 30, true) -- in VISE's units, half of the HUD's
    T.equal(#step("New", 50, nil, 3), #pieces)
    T.equal(#step("New", 50, nil, 3), 0)
end)

T.test("it shows with the whole of the money, and not with a line that changed", function()
    heard_for_long("AB")
    show_money(100, false)
    T.equal(#step("AB", 50), 0)
    show_money(100, true)
    T.equal(#step("AB", 50) > 0, true)
    show_money(0)
    T.equal(#step("AB", 50), 0)
end)

T.test("a new song goes under a line that changed", function()
    show_money(100, false)
    local pieces = step("Newer", 50)
    T.equal(pieces[1].y > 30, true)
end)

T.test("it goes away with the line it was under", function()
    show_money(100, false)
    T.equal(#step("Under", 50) > 0, true)
    show_money(0)
    T.equal(#step("Under", 50), 0)
end)

T.test("a song that starts with the app open doesn't show when it closes", function()
    show_money(0)
    T.equal(#step("Behind", 50, nil, 0.1, true), 0)
    step("Behind", 50, nil, 10, true)
    T.equal(#step("Behind", 50), 0)
end)

T.test("a line alone doesn't show in the pause menu", function()
    show_money(0)
    T.fake("MISC::_GET_PAUSE_STATE_FLAGS", "i32", 1)
    T.equal(#step("Paused", 50), 0)
    T.fake("MISC::_GET_PAUSE_STATE_FLAGS", "i32", 0)
    T.equal(#step("Paused", 50) > 0, true)
end)

T.test("each letter is drawn twice, and the spaces aren't", function()
    show_money(100)
    T.equal(#step("A B", 50), PIECES_OF_ICON + 4)
    T.equal(#step("A B", 0), PIECES_OF_ICON - 1 + 4)
end)

T.test("the line is grey while the game is asking which money to use", function()
    show_money(100, true, true)
    local grey = step("A", 50)
    T.equal(grey[2].color[1], grey[2].color[2])
    T.equal(grey[#grey].color[1], 102) -- the text, as grey as the game's own
    show_money(100)
    local lit = step("A", 50)
    T.equal(lit[2].color[1] > lit[2].color[2], true)
    T.equal(lit[#lit].color[1], 249)
end)

T.test("it goes by the size of the player's screen", function()
    T.fake_out_buf("GRAPHICS::GET_ACTUAL_SCREEN_RESOLUTION", 1, "i32", 3440)
    T.fake_out_buf("GRAPHICS::GET_ACTUAL_SCREEN_RESOLUTION", 2, "i32", 1440)
    step("A", 50)
    T.equal(Draw.width(), 2580)
end)

T.test("a long title is cut", function()
    local pieces = step(string.rep("W", 200), 50)
    local first, last = pieces[PIECES_OF_ICON + 1], pieces[#pieces]
    T.equal(last.x - first.x < 450, true)
    T.equal(last.x - first.x > 400, true)
    T.equal(last.width ~= first.width, true) -- the dots
end)

T.test("the game's letters take the place of ours", function()
    show_money(100)
    T.equal(asked, 1) -- once, when the line first had to show
    T.equal(step("AЯ", 50)[4].picture, "roboto")

    vise.events.emit("lastfm.letters", {
        picture = { key = "game", name = "game" },
        width = 2048,
        height = 512,
        outline = 256,
        letters = { "65 0 0 50 70 -3 -50 33.25" },
    })
    T.wait(0)
    local pieces = step("AЯ", 50)
    T.equal(pieces[4].picture, "game")
    T.equal(pieces[5].picture, "roboto") -- the game has no Cyrillic
end)

T.test("the plugin gets the line when it is the one to draw it", function()
    local told: { any } = {}
    vise.events.on("lastfm.line", function(message: any)
        table.insert(told, message)
    end)
    local function show_plugin_money(opacity: number, right: number, is_choosing: boolean?)
        vise.events.emit("lastfm.money", {
            opacity = opacity,
            right = right,
            top = 100,
            is_choosing = is_choosing == true,
            is_full = true,
            home_right = 3000,
            home_top = 20,
            plugin_draws = true,
        })
        T.wait(0)
    end

    heard_for_long("AЯ")
    T.wait(0)
    told = {}
    show_plugin_money(50, 3000)
    T.equal(#step("AЯ", 50), 0) -- or it would show twice
    T.wait(0)
    T.equal(#told, 1)
    T.equal(told[1].opacity, 0.5)
    T.equal(told[1].right, 3000)
    T.equal(told[1].top, 100)
    T.equal(#told[1].pieces, PIECES_OF_ICON + 4)
    T.equal(told[1].pieces[1], "0 -70 -1.5 72 72 0 0 255 255 255")
    T.equal(string.sub(told[1].pieces[4], 1, 2), "1 ") -- an outline of the game's
    T.equal(string.find(told[1].pieces[4], " 50 70 0 256 17 17 17$") ~= nil, true)
    T.equal(string.sub(told[1].pieces[5], 1, 2), "0 ")

    show_plugin_money(100, 2900) -- the same line, somewhere else
    step("AЯ", 50)
    T.wait(0)
    T.equal(told[2].right, 2900)
    T.equal(told[2].pieces, nil)

    step("AЯ", 60)
    T.wait(0)
    T.equal(#told[3].pieces, PIECES_OF_ICON + 4)

    local seen = #told
    for _, is_choosing in { true, false } do -- into a store and out of it, with the same song
        show_plugin_money(100, 2900, is_choosing)
        step("AЯ", 60)
        T.wait(0)
        local pieces = told[#told].pieces
        local color = if is_choosing then " 102 102 102$" else " 249 249 249$"
        T.equal(string.find(pieces[#pieces], color) ~= nil, true)
    end
    T.equal(#told, seen + 2)
    told = { told[1], told[2], told[3] }

    step("AЯ", 60, nil, 0.1, true) -- the app opens
    step("AЯ", 60, nil, 0.1, true)
    T.wait(0)
    T.equal(#told, 4) -- once is enough
    T.equal(told[4].opacity, 0)

    step("AЯ", 60)
    T.wait(0)
    T.equal(#told[5].pieces, PIECES_OF_ICON + 4)

    step(string.rep("i", 200), 60) -- the most letters that fit
    T.wait(0)
    T.equal(#told[6].pieces < 400, true)
    show_money(0)
end)
