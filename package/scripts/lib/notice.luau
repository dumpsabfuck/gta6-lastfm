-- The notice on the side of the screen when a song is scrobbled.

local Language = require("@/language")
local Settings = require("@/settings")

local WAIT = 2 -- seconds without another scrobble: many may go at once when the connection is back, and get one notice
local DURATION = 6 -- seconds
local LONGEST = 200 -- bytes. The game takes 255, icon included
local ICON = "BLIP_LASTFM"

local told: number? = nil -- how many scrobbles it has heard of
local pending = 0
local wait = 0
local song = { artist = "", title = "" }
local icon_path: string? = nil
local icon: string? = nil

local Notice = {}

-- The game draws a map icon where a text has its name between "~". Ours is not one of them, so VISE adds it.
local function load_icon(): string?
    local map = (vise.gameui :: any).map
    local sprite, problem = map.sprite_add("lastfm", { image = icon_path, frame = "none" })
    if type(sprite) ~= "number" or not map.sprite_swap(ICON, sprite) then
        vise.log("[lastfm] no icon in the notices: " .. tostring(problem))
        return nil
    end
    return " ~" .. ICON .. "~"
end

local function shorten(text: string): string
    if #text <= LONGEST then
        return text
    end
    local cut = string.gsub(string.sub(text, 1, LONGEST), "[\xC0-\xFF]?[\x80-\xBF]*$", "") -- only whole letters
    return cut .. "…"
end

function Notice.update(state: any)
    local new = state.sent - (told or state.sent)
    told = state.sent
    icon_path = state.icon_path
    if new > 0 and Settings.get("notify") then
        pending += new
        wait = WAIT
        song = state.last_sent
    end
end

function Notice.step(elapsed: number)
    if pending == 0 then
        return
    end
    wait -= elapsed
    if wait > 0 then
        return
    end

    local text = if pending == 1 then "+ " .. song.artist .. " - " .. song.title else Language.scrobbles(pending)
    pending = 0
    icon = icon or load_icon()
    text = shorten((string.gsub(text, "~", "-"))) .. (icon or "")
    local id, problem = vise.gameui.notice("toast", "", text, nil, DURATION)
    if type(id) ~= "number" then
        vise.log("[lastfm] no notice: " .. tostring(problem))
    end
end

return Notice
