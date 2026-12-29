-- The buttons of the app on the phone.
local T = require("vise_test")
local Buttons = require("buttons")

local KEYS = { up = "UP", down = "DOWN", left = "LEFT", right = "RIGHT", accept = "ENTER", back = "BACKSPACE" }
local PAD =
    { up = "DPAD_UP", down = "DPAD_DOWN", left = "DPAD_LEFT", right = "DPAD_RIGHT", accept = "A", back = "B" }
local DIRECTIONS = {
    up = { 0x911CB09E, 0x0DC15ADD, 0x6319DB71 },
    down = { 0x4403F97F, 0xB1DA5574, 0x05CA7C52 },
    left = { 0xAD7FCC5B, 0x1AF81D9E, 0xA65EBAB4 },
    right = { 0x65F9EC5B, 0x82A9B758, 0xDEB34313 },
}

local function release_all()
    T.fake("PAD::IS_CONTROL_PRESSED", "b", false)
    T.wait(0)
    Buttons.reset()
    for _ = 1, 5 do
        Buttons.update(1)
    end
end

local function pressed(): string
    T.wait(0)
    local names = {}
    for name, is_pressed in Buttons.update(0.01) do
        if is_pressed then
            table.insert(names, name)
        end
    end
    return table.concat(names, " ")
end

T.test("each key and each button of the pad is its own, and counts once while held", function()
    for name, key in KEYS do
        release_all()
        T.hold(key)
        T.equal(pressed(), name)
        T.equal(pressed(), "")
        T.release(key)

        release_all()
        T.pad_hold(PAD[name])
        T.equal(pressed(), name)
        T.equal(pressed(), "")
        T.pad_release(PAD[name])
    end
end)

local function is_blocked(controls: { number }): boolean
    local blocked = {}
    for _, call in T.calls("PAD::DISABLE_CONTROL_ACTION", "i32,u32,b") do
        blocked[call[2]] = true
    end
    for _, control in controls do
        if not blocked[control] then
            return false
        end
    end
    return true
end

-- What happens in each frame while a button is held: "x" when it is blocked, "!" when the phone sees it and "." when the
-- game still doesn't say that it is pressed, because it was blocked in the frame before.
local function hold(name: string, reads_pad: boolean): string
    release_all()
    local frames, presses, was_blocked = "", 0, false
    for _ = 1, 60 do
        T.reset() -- or the calls would be the ones of many frames
        T.fake("PAD::IS_CONTROL_PRESSED", "b", not was_blocked)
        if reads_pad then
            T.pad_hold(PAD[name])
        end
        if table.find(string.split(pressed(), " "), name) then
            presses += 1
        end
        local is_seen = not was_blocked
        was_blocked = is_blocked(DIRECTIONS[name])
        frames ..= if was_blocked then "x" elseif is_seen then "!" else "."
    end
    T.reset()
    T.equal(presses, 1)
    return frames
end

T.test("the phone never sees a direction, however long it is held", function()
    for _, reads_pad in { true, false } do
        local up = hold("up", reads_pad)
        T.equal(string.sub(up, 1, 1), "x")
        T.equal(string.find(up, "!", 1, true), nil)
        T.equal(string.find(up, ".", 1, true) ~= nil, not reads_pad) -- it is freed to see whether it is still held
        for name in DIRECTIONS do
            T.equal(hold(name, reads_pad), up)
        end
    end
end)
