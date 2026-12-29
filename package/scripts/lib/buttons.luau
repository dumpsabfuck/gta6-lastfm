-- The buttons of the app, kept from the phone while it is open.
--
-- The game doesn't tell when a blocked control is pressed. So each button is only blocked when it goes down, long
-- enough for the phone to miss it, and then freed for a moment to see whether the player still holds it.

local LOOK_TICKS = 2 -- how long a button stays free before it counts as released

export type Name = "up" | "down" | "left" | "right" | "accept" | "back"

type Button = {
    controls: { number }, -- the game's names for it: in menus, in scripts and in the front end
    pad: string,
    keys: { string },
    block_time: number, -- seconds: about a tap
    is_down: boolean?, -- nil until it is first read: a button held since before the app opened doesn't count
    is_hidden: boolean, -- it can't be read while blocked
    blocked_for: number,
    free_ticks: number,
}

local function button(controls: { number }, pad: string, keys: { string }, block_time: number): Button
    return {
        controls = controls,
        pad = pad,
        keys = keys,
        block_time = block_time,
        is_down = nil,
        is_hidden = false,
        blocked_for = 0,
        free_ticks = LOOK_TICKS,
    }
end

local BUTTONS: { [Name]: Button } = {
    up = button({ 0x911CB09E, 0x0DC15ADD, 0x6319DB71 }, "DPAD_UP", { "UP" }, 0.15),
    down = button({ 0x4403F97F, 0xB1DA5574, 0x05CA7C52 }, "DPAD_DOWN", { "DOWN" }, 0.15),
    left = button({ 0xAD7FCC5B, 0x1AF81D9E, 0xA65EBAB4 }, "DPAD_LEFT", { "LEFT" }, 0.15),
    right = button({ 0x65F9EC5B, 0x82A9B758, 0xDEB34313 }, "DPAD_RIGHT", { "RIGHT" }, 0.15),
    accept = button({ 0x43DBF61F, 0x37933367, 0xC7B5340A }, "A", { "ENTER" }, 0.25),
    back = button({ 0x308588E6, 0x22A3B800, 0x156F7119 }, "B", { "BACKSPACE", "ESCAPE" }, 0.25),
}

-- The app doesn't use them, but the phone would: its reminders, its other button and the phone itself.
local UNUSED_CONTROLS = {
    0xFBD7B3E6, 0xA4DB0458, 0x6DB8C62F, 0xD596CFB0, 0x771D6E13, 0x7C0162C0, 0x4CF871D0,
}

local Buttons = {}

local function is_control_pressed(controls: { number }): boolean
    for _, control in controls do
        if vise.native.call("PAD::IS_CONTROL_PRESSED", "i32,u32->b", 0, control) then
            return true
        end
    end
    return false
end

local function is_key_down(keys: { string }): boolean
    for _, key in keys do
        if vise.input.is_down(key :: any) then
            return true
        end
    end
    return false
end

local function block(controls: { number })
    for _, control in controls do
        vise.native.call("PAD::DISABLE_CONTROL_ACTION", "i32,u32,b->", 0, control, false)
    end
end

-- Returns true on the tick the button goes down.
local function read(self: Button, elapsed: number): boolean
    local from_game = is_control_pressed(self.controls)
    local was_down = self.is_down
    if from_game or vise.input.pad_is_down(self.pad :: any) or is_key_down(self.keys) then
        self.is_down = true
        self.is_hidden = from_game
        self.blocked_for = self.block_time
        self.free_ticks = 0
        return was_down == false
    end

    self.blocked_for -= elapsed
    if self.blocked_for <= 0 then
        self.free_ticks += 1
    end
    self.is_down = self.is_hidden and self.free_ticks <= LOOK_TICKS
    return false
end

function Buttons.reset()
    for _, self in BUTTONS do
        self.is_down = nil
    end
end

-- Reads every button, blocks them for the phone, and returns the ones that went down.
function Buttons.update(elapsed: number): { [Name]: boolean }
    local pressed = {}
    for name, self in BUTTONS do
        pressed[name] = read(self, elapsed)
    end

    block(UNUSED_CONTROLS)
    for _, self in BUTTONS do
        if self.blocked_for > 0 then
            block(self.controls)
        end
    end
    return pressed
end

function Buttons.is_down(name: Name): boolean
    return BUTTONS[name].is_down == true
end

return Buttons
