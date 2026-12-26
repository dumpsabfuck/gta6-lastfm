-- The texts in the language of the game.
local T = require("vise_test")
local Language = require("language")

local function speak(tag: string)
    T.fake("LOCALIZATION::GET_CURRENT_LANGUAGE", "u32", vise.joaat(tag))
    Language.update()
end

local function check_texts(language: any, texts: any, english: any)
    for key in english do
        if not texts[key] then
            T.fail(language.tags[1] .. " has no " .. key)
        end
    end
    for key in texts do
        if not english[key] then
            T.fail(language.tags[1] .. " has " .. key .. ", and English doesn't")
        end
    end
end

T.test("every language has every text", function()
    local english = Language.all[1]
    for _, language in Language.all do
        T.truthy(language.many_scrobbles)
        check_texts(language, language.plays, english.plays)
        if language.app then
            check_texts(language, language.app, english.app)
        end
    end
end)

T.test("it speaks the language of the game", function()
    speak("pt")
    T.equal(Language.plays(0), "Nenhum scrobble nesta música")
    T.equal(Language.plays(1), "1 scrobble nesta música")
    T.equal(Language.plays(12), "12 scrobbles nesta música")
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
