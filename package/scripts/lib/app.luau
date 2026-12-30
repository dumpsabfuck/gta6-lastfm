-- The Last.fm app on the phone.

local Draw = require("ui_kit_draw")

local Buttons = require("@/buttons")
local HudLine = require("@/hud_line")
local Page = require("@/app_page")
local Screen = require("@/phone_screen")

local BLOCK_AFTER_CLOSING = 0.5 -- seconds, or the phone would also see the button that closed the app
local GAME_ICON = "0x7B83E24910C3369E" -- app_icon_news, which is red like ours

local tile: number? = nil
local has_tried_tile = false
local is_open = false
local since_closed = BLOCK_AFTER_CLOSING

local App = {}

local function add_tile()
    has_tried_tile = true
    local icon = Draw.picture("@/assets/icon.png")
    local id, problem = vise.gameui.phone.app_add("lastfm", "last.fm", if icon then icon.key else GAME_ICON)
    if problem == "not_supported" then -- on some launches, VISE can't put a picture of ours on the phone
        id, problem = vise.gameui.phone.app_add("lastfm", "last.fm", GAME_ICON)
    end
    if type(id) == "number" then
        tile = id
    else
        vise.log("[lastfm] no app on the phone: " .. tostring(problem))
    end
end

-- While our screen is up, the phone's pages must not turn behind it.
local function hold_phone(is_held: boolean)
    vise.gameui.phone.overlay_set(tile, is_held)
end

local function open(state: any)
    is_open = true
    hold_phone(true)
    Page.reset(state)
    Buttons.reset()
    HudLine.load_letters() -- the alerts show in them
end

local function close()
    is_open = false
    hold_phone(false)
    since_closed = 0
end

local function handle_buttons(elapsed: number)
    local pressed = Buttons.update(elapsed)
    if pressed.up then
        Page.move(-1)
    elseif pressed.down then
        Page.move(1)
    elseif pressed.left then
        Page.slide(-1)
    elseif pressed.right then
        Page.slide(1)
    elseif pressed.accept then
        Page.press()
    elseif pressed.back and not Page.back() then
        close()
    end
end

local function step_open(elapsed: number, state: any)
    if not vise.gameui.phone.is_open() then
        close()
        return
    end

    Page.update(elapsed, state)
    handle_buttons(elapsed)
    if not is_open then
        return
    end

    local problem = Screen.draw(elapsed, function()
        Page.draw(state)
    end)
    if problem then
        vise.log("[lastfm] app closed: " .. problem)
        close()
    end
end

local function step_closed(elapsed: number)
    Screen.close(elapsed)
    since_closed += elapsed
    if since_closed < BLOCK_AFTER_CLOSING or Buttons.is_down("back") then
        Buttons.update(elapsed)
    end
end

function App.step(elapsed: number, state: any)
    if not has_tried_tile and vise.gameui.available() then
        add_tile()
    end
    if not tile then
        return
    end

    local presses = vise.gameui.phone.app_poll(tile)
    if type(presses) == "number" and presses > 0 and not is_open and Screen.is_free() then
        open(state)
    end

    if is_open then
        step_open(elapsed, state)
    else
        step_closed(elapsed)
    end
end

function App.is_open(): boolean
    return is_open
end

function App.unload()
    Screen.unload()
    if tile then
        vise.gameui.phone.app_remove(tile)
    end
end

return App
