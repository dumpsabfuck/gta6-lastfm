-- Draws on the screen of the phone in the character's hand. Worked out by vise-trailer and Palmshift, and documented by
-- phone-kit (https://github.com/dazacode/phone-kit).

local Draw = require("ui_kit_draw")

local Game = require("@/game")

local WIDTH, HEIGHT, FORMAT = 690, 1206, 28
local FRAMES_BEFORE_SHOWING = 3 -- a new screen starts with garbage
local FREE_AFTER = 0.5 -- seconds: the game may still be drawing the last frames
local PATIENCE = 3 -- seconds for the character to take the phone out

local target: number? = nil -- our screen
local phone: any = nil
local original: number? = nil -- the phone's own screen, while ours is in its place
local frames = 0
local waiting = 0
local free_in = FREE_AFTER

local Screen = {}

local function find_phone(): any
    local player = vise.native.call("PLAYER::PLAYER_PED_ID", "->h")
    if not Game.exists(player) then
        return nil
    end

    local model = vise.native.call("MOBILE::_GET_MOBILE_PHONE_MODEL_FOR_PED", "h->u32", player)
    for _, hand in { "RIGHT", "LEFT" } do
        local held = vise.native.call(`ENTITY::_GET_ENTITY_ATTACHED_TO_PED_{hand}_HAND`, "h->h", player)
        if Game.exists(held) and vise.native.call("ENTITY::GET_ENTITY_MODEL", "h->u32", held) == model then
            return held
        end
    end
    return nil
end

local function put_on_phone(screen: number)
    vise.native.call("GRAPHICS::_UPDATE_RENDER_TARGET_ON_ENTITY", "h,i32,i32->i32", phone, 0, screen)
end

local function restore()
    if original and Game.exists(phone) then
        put_on_phone(original)
    end
    original = nil
end

-- Returns why there is no screen, or nil when there is one or the phone is still on its way.
local function create(held: any, elapsed: number): string?
    if not held then
        waiting += elapsed
        return if waiting > PATIENCE then "there is no phone in hand" else nil
    end

    local allocate = "GRAPHICS::_ALLOCATE_RENDER_TARGET"
    local new = vise.native.call(allocate, "i32,i32,i32,b->i32", WIDTH, HEIGHT, FORMAT, false)
    if new <= 0 then
        return "the game has no screen to spare"
    end
    target = new
    phone = held
    frames = 0
    free_in = FREE_AFTER
    return nil
end

-- Returns why it can't draw anymore, or nil while all is well.
function Screen.draw(elapsed: number, draw_page: () -> ()): string?
    local held = find_phone()
    if not target then
        local problem = create(held, elapsed)
        if not target then
            return problem
        end
    elseif held ~= phone then
        return "the phone is gone"
    end

    if frames == FRAMES_BEFORE_SHOWING then
        original = vise.native.call("HUD::_GET_ENTITY_RENDER_TARGET_ID", "h,i32->i32", phone, 0)
        put_on_phone(target :: number)
    end
    frames += 1

    local game_target = vise.native.call("HUD::GET_DEFAULT_SCRIPT_RENDERTARGET_RENDER_ID", "->i32")
    Draw.begin_frame(elapsed)
    if Draw.backend() ~= "game" then -- it would draw over the whole screen instead
        Draw.end_frame()
        return "VISE can't draw in this version of the game"
    end

    local game_width, game_height = Draw.width(), Draw.height()
    Draw.set_screen(WIDTH, HEIGHT)
    vise.native.call("HUD::SET_TEXT_RENDER_ID", "i32->", target)
    local ok, problem = pcall(draw_page)
    vise.native.call("HUD::SET_TEXT_RENDER_ID", "i32->", game_target)
    Draw.set_screen(game_width, game_height)
    Draw.end_frame()
    return if ok then nil else tostring(problem)
end

-- Gives the phone its own screen back at once, and frees ours a little later. Call it on every tick while closed.
function Screen.close(elapsed: number)
    waiting = 0
    if not target then
        return
    end

    restore()
    free_in -= elapsed
    if free_in <= 0 then
        vise.native.call("GRAPHICS::_DEALLOCATE_RENDER_TARGET", "i32->", target)
        target = nil
        phone = nil
    end
end

function Screen.is_free(): boolean
    return target == nil
end

-- The game may still be drawing on our screen, so it stays in memory.
function Screen.unload()
    restore()
end

return Screen
