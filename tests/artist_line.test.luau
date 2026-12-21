-- The scrobbles under the artist, on the radio.
local T = require("vise_test")

local ARTIST_LABEL, TITLE_LABEL = 3, 4

local last_line: any = nil
vise.events.on("lastfm.artist_line", function(line: any)
    last_line = line
end)

local function tell(plays: number?)
    vise.events.emit("lastfm.state", {
        account = "signed_in",
        user = "player",
        sent = 0,
        song = {
            artist = "VAN HALEN",
            title = "Panama",
            artist_label = ARTIST_LABEL,
            title_label = TITLE_LABEL,
            plays = plays,
        },
    })
    T.wait(1000)
end

T.test("the radio shows the plays, under a new label each time", function()
    tell(7)
    T.equal(last_line.artist, ARTIST_LABEL)
    T.equal(last_line.title, TITLE_LABEL)

    local first = last_line.shown
    tell(8)
    T.equal(last_line.shown ~= first, true)
end)

T.test("without plays, the radio is the game's", function()
    tell(nil)
    T.equal(last_line.shown, nil)
end)
