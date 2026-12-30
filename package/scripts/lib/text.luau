-- Writes on the phone in Roboto, because VISE's own font is missing most accented letters.

local Draw = require("ui_kit_draw")

local FONT = require("@/font")
local SMALL, BIG = FONT.fonts[1], FONT.fonts[2]
local MISSING = string.byte("?")
local SPACE = string.byte(" ")
local ELLIPSIS = 0x2026
local SMALLEST = 0.88 -- a text that doesn't fit shrinks this much before it is cut

export type Options = {
    size: number,
    color: Draw.Color,
    room: number, -- the most it may take, in pixels
}

local Text = {}

local function font_for(size: number): any
    return if size > 40 then BIG else SMALL
end

local function measure(codes: { number }, size: number): number
    local font = font_for(size)
    local width = 0
    for _, code in codes do
        width += (font.glyphs[code] or font.glyphs[MISSING])[6]
    end
    return width * size / font.size
end

-- By hand, because VISE's Luau has no utf8 library.
function Text.to_codes(text: string): { number }
    local codes = {}
    for character in string.gmatch(text, "[%z\1-\127\194-\244][\128-\191]*") do
        local bytes = { string.byte(character, 1, -1) }
        local code = if #bytes == 1 then bytes[1] else bit32.band(bytes[1], bit32.rshift(0x7F, #bytes))
        for i = 2, #bytes do
            code = code * 64 + bytes[i] % 64
        end
        table.insert(codes, code)
    end
    return codes
end

local function cut(codes: { number }, size: number, room: number)
    local ellipsis = measure({ ELLIPSIS }, size)
    while #codes > 1 and measure(codes, size) > room - ellipsis do
        table.remove(codes)
    end
    table.insert(codes, ELLIPSIS)
end

function Text.width(text: string, size: number): number
    return measure(Text.to_codes(text), size)
end

function Text.write(text: string, x: number, y: number, options: Options)
    local picture = Draw.picture("@/assets/font.png")
    if not picture then
        return
    end

    local codes, size, room = Text.to_codes(text), options.size, options.room
    local width = measure(codes, size)
    if width > room then
        local smaller = size * math.max(room / width, SMALLEST)
        y += (size - smaller) / 2
        size = smaller
        if measure(codes, size) > room + 0.5 then
            cut(codes, size, room)
        end
    end

    local font = font_for(size)
    local scale = size / font.size
    for _, code in codes do
        local glyph = font.glyphs[code] or font.glyphs[MISSING]
        local left, top, glyph_width, glyph_height, offset, advance = table.unpack(glyph)
        if code ~= SPACE then -- VISE only draws so many pieces in a frame
            Draw.image(picture, x + offset * scale, y, glyph_width * scale, glyph_height * scale, options.color, {
                left / FONT.width,
                top / FONT.height,
                (left + glyph_width) / FONT.width,
                (top + glyph_height) / FONT.height,
            })
        end
        x += advance * scale
    end
end

function Text.write_centered(text: string, center: number, y: number, options: Options)
    local width = math.min(Text.width(text, options.size), options.room)
    Text.write(text, center - width / 2, y, options)
end

return Text
