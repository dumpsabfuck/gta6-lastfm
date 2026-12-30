-- The texts in the language of the game.
local T = require("vise_test")
local Language = require("language")

local function speak(tag: string)
    T.fake("LOCALIZATION::GET_CURRENT_LANGUAGE", "u32", vise.joaat(tag))
    Language.update()
end

-- The line breaks and the numbers of a text, which the code counts on.
local function count(text: string, pattern: string): number
    local _, found = string.gsub(text, pattern, "")
    return found
end

-- Every text of English, lists included, and nothing else.
local function check_texts(path: string, texts: any, english: any)
    if type(texts) ~= type(english) then
        T.fail(`{path} is a {type(texts)}, not a {type(english)}`)
    elseif type(english) == "table" then
        for key, expected in english do
            check_texts(`{path}.{key}`, texts[key], expected)
        end
        for key in texts do
            if english[key] == nil then
                T.fail(`{path}.{key} isn't in English`)
            end
        end
    elseif count(texts, "\n") ~= count(english, "\n") then
        T.fail(`{path} doesn't break its lines like English`)
    elseif count(texts, "%%d") ~= count(english, "%%d") then
        T.fail(`{path} doesn't have the numbers of English`)
    end
end

T.test("every language has every text", function()
    local english = Language.all[1]
    for _, language in Language.all do
        local tag = language.tags[1]
        T.truthy(language.many_scrobbles)
        check_texts(`{tag}.plays`, language.plays, english.plays)
        if language.app then
            check_texts(`{tag}.app`, language.app, english.app)
        end
    end
end)

T.test("it speaks the language of the game", function()
    speak("pt")
    T.equal(Language.plays(0), "Nenhum scrobble nessa música")
    T.equal(Language.plays(1), "1 scrobble nessa música")
    T.equal(Language.plays(12), "12 scrobbles nessa música")
end)

T.test("the app is in English when its font lacks the letters", function()
    speak("ja")
    T.equal(Language.plays(2), "この曲のScrobble数: 2")
    T.equal(Language.app_plays(2), "2 scrobbles of this song")
end)

T.test("a language it doesn't know is English", function()
    speak("tlh")
    T.equal(Language.plays(2), "2 scrobbles of this song")
end)
