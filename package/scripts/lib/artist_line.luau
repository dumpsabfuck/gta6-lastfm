-- The player's scrobbles of the song, in a line under the artist on the game's radio menu.

local Language = require("@/language")

local TEXTS = 8 -- the menu may keep a text it has already shown, so each new one goes under another label

local turn = 0
local last_text = ""

local ArtistLine = {}

function ArtistLine.clear()
    last_text = ""
    vise.events.emit("lastfm.artist_line", {})
end

function ArtistLine.update(state: any)
    local song = state.song
    if not song or not song.plays then
        if last_text ~= "" then
            ArtistLine.clear()
        end
        return
    end

    local text = song.artist .. "~n~" .. Language.plays(song.plays)
    if text .. song.title_label == last_text then
        return
    end
    last_text = text .. song.title_label

    turn = turn % TEXTS + 1
    local label = vise.joaat("lastfm_artist_line_" .. turn)
    local ok, problem = vise.gameui.text_set(label, text)
    if not ok then
        vise.log("[lastfm] can't write on the radio: " .. tostring(problem))
        return
    end
    vise.events.emit("lastfm.artist_line", { artist = song.artist_label, title = song.title_label, shown = label })
end

return ArtistLine
