return {
    -- What the game may call this language.
    tags = { "en", "en-us", "en-gb", "american", "english" },

    plays = {
        none = "No scrobbles of this song yet",
        one = "1 scrobble of this song",
        many = "%d scrobbles of this song",
    },
    many_scrobbles = "+ %d scrobbles",

    app = {
        now_playing = "NOW PLAYING",
        silence = "Nothing playing",
        what_counts = "Only what's on in Scrobble counts",
        looking_up = "Looking up your scrobbles…",
        about_lastfm = "last.fm",
        -- These three always have two lines, because nothing wraps them.
        about_lastfm_hint = "A site that keeps a history\nof what you listen to",
        about_scrobble = "Scrobble",
        about_scrobble_hint = "To send a song\nto that history",
        about_app = "This app",
        about_app_hint = "Scrobbles what you listen to\nhere in Leonida",
        send = "Scrobble",
        car_radio = "Car radio",
        headphones = "Headphones",
        world_radios = "Radios nearby",
        include_mods = "Pirate radio stations",
        alerts = "On-screen alerts",
        announce_songs = "When a song starts",
        notify = "When it goes to last.fm",
        sign_in = "Connect last.fm",
        approve_in_browser = "Approve it on your computer",
        approve_in_browser_hint = "Tap again to reopen it",
        sign_in_failed = "That didn't work",
        sign_in_failed_hint = "Tap to try again",
        me = "Account",
        connected = "Your scrobbles go to this account",
        all_off = "Everything's off",
        car_radio_hint = "When you're in a car",
        headphones_hint = "When you have them on",
        world_radios_hint = "Speakers and other cars",
        include_mods_hint = "The ones other mods add",
        announce_songs_hint = "Its name in the screen corner",
        notify_hint = "An alert for every scrobble",
        levels = { "All", "Close", "Next to you" }, -- of the radios nearby
        level_hints = { "Even the faintest ones", "Only the ones you hear well", "Only the ones right next to you" },
        -- What is on, in a line like "Car, headphones and radios nearby". The app makes the first letter a capital.
        short = {
            car_radio = "Car",
            headphones = "headphones",
            world_radios = "radios nearby",
            announce_songs = "At the start",
            notify = "on scrobble",
        },
        last = " and ", -- before the last of them
        sign_out = "Sign out",
        confirm_sign_out = "Tap again to sign out",
        update = "New update available",
        update_hint = "Download it on your computer",
        update_opened = "Continue on your computer",
        update_opened_hint = "Close the game to install it",
    },
}
