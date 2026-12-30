-- Lines in the letters the game writes with. The plugin draws those from the player's own copy, and ours are for the ones
-- it lacks. Everything is in units of the game's screen, 2160 high.

local Draw = require("ui_kit_draw")

local Text = require("@/text")

-- A letter is { x, y, width, height, left, top, advance }, in pixels of the picture.
export type Sheet = {
    picture: Draw.Picture?,
    width: number,
    height: number,
    outline: number, -- how far down the outline of a letter is
    scale: number, -- units to a pixel
    letters: { [number]: { number } },
}
export type Piece = { sheet: Sheet, letter: { number }, x: number, y: number } -- from the start of the line it stands on
export type Line = { pieces: { Piece }, width: number }

local ELLIPSIS, MISSING, SPACE = 0x2026, string.byte("?"), string.byte(" ")

local HUD_SCALE = 0.5 -- VISE counts 1080 to a screen

local Letters = { scale = HUD_SCALE }

-- What `draw` draws comes out `size` times as big as on the game's screen.
function Letters.resize(size: number, draw: () -> ())
    Letters.scale = HUD_SCALE * size
    local ok, problem = pcall(draw)
    Letters.scale = HUD_SCALE -- even then, because the HUD goes on when the app fails
    if not ok then
        error(problem, 0)
    end
end

-- From the plugin's message, where each letter is a text: its code, and then its numbers.
function Letters.read(message: any): Sheet
    local letters = {}
    for _, text in message.letters do
        local numbers = {}
        for number in string.gmatch(text, "%S+") do
            table.insert(numbers, tonumber(number) :: number)
        end
        letters[table.remove(numbers, 1) :: number] = numbers
    end
    message.letters = letters
    message.scale = 1
    return message
end

-- In the first sheet that has it. The last one is ours.
local function find(code: number, sheets: { Sheet }): (Sheet, { number })
    for _, sheet in sheets do
        if sheet.letters[code] then
            return sheet, sheet.letters[code]
        end
    end
    local ours = sheets[#sheets]
    return ours, ours.letters[MISSING]
end

local function advance_of(code: number, sheets: { Sheet }): number
    local sheet, letter = find(code, sheets)
    return letter[7] * sheet.scale
end

-- Cut when it doesn't fit in the room.
function Letters.lay_out(text: string, sheets: { Sheet }, room: number): Line
    local codes = Text.to_codes(text)
    local width = 0
    for _, code in codes do
        width += advance_of(code, sheets)
    end
    if width > room then
        width += advance_of(ELLIPSIS, sheets)
        while width > room or codes[#codes] == SPACE do
            width -= advance_of(table.remove(codes) :: number, sheets)
        end
        table.insert(codes, ELLIPSIS)
    end

    local pieces: { Piece } = {}
    local x = 0
    for _, code in codes do
        local sheet, letter = find(code, sheets)
        if code ~= SPACE then
            local left, top = letter[5] * sheet.scale, letter[6] * sheet.scale
            table.insert(pieces, { sheet = sheet, letter = letter, x = x + left, y = top })
        end
        x += letter[7] * sheet.scale
    end
    return { pieces = pieces, width = width }
end

-- A part of the picture, which is `down` pixels below where it says.
function Letters.draw_part(sheet: Sheet, part: { number }, x: number, y: number, color: Draw.Color, down: number)
    local left, top, width, height = part[1], part[2] + down, part[3], part[4]
    local scale = sheet.scale * Letters.scale
    Draw.image(
        sheet.picture :: Draw.Picture,
        x * Letters.scale,
        y * Letters.scale,
        width * scale,
        height * scale,
        color,
        {
            left / sheet.width,
            top / sheet.height,
            (left + width) / sheet.width,
            (top + height) / sheet.height,
        }
    )
end

return Letters
