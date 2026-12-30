-- The mod's texts in the language of the game. To add a language, copy i18n/en.luau, translate it and list it here.
--
-- The game draws the radio's line and the notices, and has every letter. The app is drawn with our own font, which has
-- no Chinese, Japanese or Korean, so those files have no `app` and it shows in English.

local ENGLISH = require("@/i18n/en")
local LANGUAGES = {
    ENGLISH,
    require("@/i18n/de"),
    require("@/i18n/es"),
    require("@/i18n/es-mx"),
    require("@/i18n/fr"),
    require("@/i18n/it"),
    require("@/i18n/ja"),
    require("@/i18n/ko"),
    require("@/i18n/pl"),
    require("@/i18n/pt"),
    require("@/i18n/ru"),
    require("@/i18n/zh-cn"),
    require("@/i18n/zh-tw"),
} :: { any }

-- A few of the app's are lists. i18n/en.luau has them all.
export type AppTexts = {
    short: { [string]: string },
    levels: { string },
    level_hints: { string },
    [string]: string,
}

local by_hash: { [number]: any } = {}
for _, language in LANGUAGES do
    for _, tag in language.tags do
        by_hash[vise.joaat(tag)] = language
    end
end

local current: any = ENGLISH
local current_hash: number? = nil

local Language = { all = LANGUAGES }

-- Follows the game's setting. Returns true when it has changed.
function Language.update(): boolean
    local hash = vise.native.call("LOCALIZATION::GET_CURRENT_LANGUAGE", "->u32")
    if hash == current_hash then
        return false
    end

    current_hash = hash
    current = by_hash[hash]
    if not current then
        vise.log(string.format("[lastfm] no texts for the language 0x%08X, using English", hash))
        current = ENGLISH
    end
    return true
end

local function for_app(): any
    return if current.app then current else ENGLISH
end

local function format_plays(language: any, count: number): string
    if count == 0 then
        return language.plays.none
    end
    return if count == 1 then language.plays.one else string.format(language.plays.many, count)
end

function Language.app(): AppTexts
    return for_app().app
end

function Language.app_plays(count: number): string
    return format_plays(for_app(), count)
end

function Language.app_scrobbles(count: number): string
    return string.format(for_app().many_scrobbles, count)
end

function Language.plays(count: number): string
    return format_plays(current, count)
end

function Language.scrobbles(count: number): string
    return string.format(current.many_scrobbles, count)
end

return Language
