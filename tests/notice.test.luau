-- The notice of a scrobble.
local T = require("vise_test")
local IconNames = require("icon_names")
local Notice = require("notice")

local FIRST_ICON, ICONS = 0x4D535052, 64 -- the numbers VISE gives

T.test("our icon has a name for each number VISE may give it", function()
    local count = 0
    for _ in IconNames do
        count += 1
    end
    T.equal(count, ICONS)
    for number = FIRST_ICON, FIRST_ICON + ICONS - 1 do
        T.equal(vise.joaat(IconNames[number]), number)
    end
end)

-- The fake game can't show a notice or add an icon, so each try leaves a complaint in the log.
T.test("the notice goes even when the icon is refused", function()
    Notice.update({ sent = 0, icon_path = "icon.png" }) -- what was sent before gets no notice
    Notice.update({ sent = 1, icon_path = "icon.png", last_sent = { artist = "Someone", title = "Song" } })
    Notice.step(5)
    T.equal(T.log_count("no icon in the notices"), 1)
    T.equal(T.log_count("no notice:"), 1)
end)
