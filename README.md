<div align="center">

<img src="images/icon.png" width="128" alt="">

# GTA VI Last.fm <br>

[![license](https://img.shields.io/badge/license-MIT-BA0000?labelColor=222224)](LICENSE)
![gta vi](https://img.shields.io/badge/GTA%20VI-1.0.2.1-BA0000?labelColor=222224)
[![vise](https://img.shields.io/badge/VISE-1.0.0%2B-BA0000?labelColor=222224)](https://github.com/letilav0/VISE)
[![downloads](https://img.shields.io/github/downloads/dumpsabfuck/gta6-lastfm/total?color=BA0000&labelColor=222224)](https://github.com/dumpsabfuck/gta6-lastfm/releases) <br>
![documentation](https://img.shields.io/badge/Documentation-222224)
[![english](https://img.shields.io/badge/-English-F0F0F0)](README.md)
[![português](https://img.shields.io/badge/-Português%20Brasileiro-F0F0F0)](README.br.md)

Scrobble the songs you hear in GTA VI: in the car, on your headphones or from a radio nearby! <br>
Connect your account and change the settings in the Last.fm app, on your in-game phone <br>
Songs show up on screen when they start, and the radio menu shows your scrobbles of each one :)

<img src="images/app.png" width="300" alt="The Last.fm app with a song playing and 51 scrobbles of it">
<img src="images/app-signed-out.png" width="300" alt="The Last.fm app before connecting an account">

</div>
<br>

## Installation

### Windows

1. Install [VISE](https://github.com/letilav0/VISE#install-30-seconds) 1.0.0 or newer
2. Download [gta6-lastfm.zip](https://github.com/dumpsabfuck/gta6-lastfm/releases/latest/download/gta6-lastfm.zip)
3. Extract it into your game folder, where `vise.ini` is. It should look something like this:

   ```
   📂 your game folder
   ├── vise.ini
   ├── 📂 packages
   │   └── 📂 lastfm
   ├── 📂 plugins
   │   └── lastfm-lock.asi
   └── 📂 scripts
   ```

4. Start the game, take out your phone and open the Last.fm app
5. Pick `Connect last.fm` and approve it in your PC's browser
6. That's it, turn on the radio and enjoy :)

### Linux

1. Install PengVIn 0.3.1 or newer
2. Install `curl`, `xdg-utils` and `g++` too, from your distro
3. In the PengVIn launcher, open `Mods` and choose your mods folder
4. In `Browse`, install VISE from [pengvin-community-mods](https://git.gtahub.st/pengvin-community/pengvin-community-mods) (it has to be that one)
5. Download [gta6-lastfm-linux.zip](https://github.com/dumpsabfuck/gta6-lastfm/releases/latest/download/gta6-lastfm-linux.zip) and extract it into your mods folder
6. Go back to `Mods` and make sure VISE and Last.fm are both on
7. Start the game, take out your phone and open the Last.fm app
8. Pick `Connect last.fm` and approve it in your PC's browser
9. That's it, turn on the radio and enjoy :)

### Updating

When the game starts, the mod asks GitHub if there's a new version. If there is, the app shows it: <br>
pick `New update available` and the download page opens in your PC's browser.

Then close the game and extract the new ZIP over the old one. You won't lose your login or settings.

## The app

Before you connect, the app explains what Last.fm and scrobbling are. After that, it has four screens:

- Home: the song that's playing, your scrobbles of it, a bar that fills up until it scrobbles and a button for each of the other screens. On Windows, the album cover shows too.
- `Scrobble`: what counts, among `Car radio`, `Headphones`, `Radios nearby` and `Pirate radio stations`.
- `On-screen alerts`: `When a song starts` and `When it goes to last.fm`, with a preview of how each one looks in the game.
- `Account`: your Last.fm name and `Sign out`. On Windows, your photo shows in the app too, and a GIF moves, unless it's too big.

With `Radios nearby` on, move left or right below it to pick which radios count:

- `All`: even the faintest ones. It's the default.
- `Close`: only the ones you hear well.
- `Next to you`: only the ones right next to you.

## Uninstall

On Windows, delete the `packages/lastfm` folder and `plugins/lastfm-lock.asi`. To delete your login, settings and saved album covers too:

- `scripts/.data/lastfm`
- `scripts/.data/lastfm.json`

On Linux, delete the `lastfm` folder from your mods folder. To delete your login and settings too, in that same folder:

- `.pengvin/data/lastfm`
- `.pengvin/data/vise/scripts/.data/lastfm.json`

## FAQ

<details>
    <summary>
        <strong>When does a song scrobble?</strong>
    </summary>

When you've heard half of it or 4 minutes, whichever comes first. <br>
That's Last.fm's own rule, and the song has to be longer than 30 seconds.

If you walk away from a radio and come back to the same song, the mod picks up where you left off.

In the app, under `Scrobble`, you choose what counts.

</details>

<details>
    <summary>
        <strong>Where does the song show up on screen?</strong>
    </summary>

When it starts, its name shows up in the corner for about 5 seconds, where your money usually is. <br>
To see it again, press down on the D-pad: it shows up under your money.

The ring around the icon fills up as you listen, and it's full when it's time to scrobble.

On the radio menu, your scrobble count for the song is under the artist's name.

</details>

<details>
    <summary>
        <strong>Can I turn off the alerts?</strong>
    </summary>

Yes, in the app, under `On-screen alerts`:

- `When a song starts`: the song's name in the corner. With it off, you still see it when you press down on the D-pad.
- `When it goes to last.fm`: the alert for each scrobble.

</details>

<details>
    <summary>
        <strong>Does it work with stations from mods?</strong>
    </summary>

Yes, just turn on `Pirate radio stations` under `Scrobble`, in the app.

If the mod plays your Spotify and Spotify already scrobbles on its own, leave it off. <br>
Otherwise, every song will scrobble twice.

If a mod replaces the songs on the game's own stations, they scrobble even with the option off. <br>
There's no way to tell them from the original ones.

</details>

<details>
    <summary>
        <strong>What if my internet goes down?</strong>
    </summary>

Your scrobbles are saved on your PC and sent when it's back. <br>
If you close the game before that, they'll be sent the next time you play.

Just don't wait more than two weeks, because Last.fm doesn't accept scrobbles that old.

</details>

<details>
    <summary>
        <strong>What if the game updates?</strong>
    </summary>

The mod only works on the game version at the top of this page. <br>
On any other, the app won't be on your phone, and you'll have to wait for a new version of the mod.

</details>

<details>
    <summary>
        <strong>Can the mod see my password?</strong>
    </summary>

No. You log in on Last.fm's website, and the mod only gets an access key.

On Windows, the key is in `scripts/.data/lastfm`, encrypted with your Windows account.

On Linux, it's in `.pengvin/data/lastfm/account`, in your mods folder, and it's **not encrypted**. <br>
Only your user can open the file, but any program you run can read it.

To sign out, open `Account` in the app, pick `Sign out` and press again to confirm. <br>
To cut off the mod's access, remove it [in your Last.fm settings](https://www.last.fm/settings/applications).

</details>

<details>
    <summary>
        <strong>Can I change the language?</strong>
    </summary>

The mod uses the same language as the game, so just change it there. <br>
In Chinese, Japanese and Korean, the app is in English, but the rest is translated.

Found a mistake in a translation? They're all in [`i18n`](package/scripts/lib/i18n).

To add a language:

1. Copy `en.luau` and translate it
2. In `tags`, put the new language's codes
3. Add the file to the list in [`language.luau`](package/scripts/lib/language.luau)

</details>

<details>
    <summary>
        <strong>How do I build it?</strong>
    </summary>

First, create a [Last.fm API key](https://www.last.fm/api/account/create).

On Windows, you'll need Visual Studio 2022 with C++, CMake 3.25 and Python 3:

```powershell
$env:LASTFM_API_KEY = "your key"
$env:LASTFM_API_SECRET = "your secret"
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release
cmake --install build --config Release --prefix "{GAME_FOLDER_PATH}"
```

On Linux, you'll need GCC 14 and CMake 3.25:

```sh
export LASTFM_API_KEY="your key"
export LASTFM_API_SECRET="your secret"
cmake -S . -B build
cmake --build build
ctest --test-dir build
cmake --install build --prefix "{MODS_FOLDER_PATH}"
```

</details>

<details>
    <summary>
        <strong>How does it work under the hood?</strong>
    </summary>

The scripts in `package/scripts` handle what you see. <br>
Every second, they tell the plugin what's playing. The plugin's code is in `src`:

- `listener.cpp`: measures how much of each song you've heard, leaving out the time it's paused.
- `catalog.cpp`: finds the song on Last.fm. <br>
  The game writes "TRAVIS SCOTT FT. PLAYBOI CARTI", but Last.fm has it under a single artist. <br>
  Sometimes the guest is in the title. If there's more than one version, the one with the most listeners wins.
- `scrobbler.cpp`: sends the scrobbles.
- `worker.cpp`: keeps the network on its own thread, so it never freezes the game.
- `update.cpp`: asks GitHub if there's a new version of the mod.
- `photo.cpp`: gets your Last.fm photo and cuts it in a circle. With a GIF, it does that to every frame.
- `cover.cpp`: downloads the album cover from Last.fm and keeps the last 300 on your PC, so it doesn't ask again.
- `world_radio.cpp`: finds the speakers, boomboxes and cars near you.
- `money_hud.cpp`: finds your money on the screen.
- `font_library.cpp`: asks the game for the file with its fonts.
- `hud_letters.cpp`: draws the letters of the song's name and of the scrobble alert with the game's own fonts.
- `src/windows` and `src/linux`: what's different on each system.

Only `font_library.cpp`, `game.cpp`, `money_hud.cpp` and `world_radio.cpp` use memory addresses from the game. <br>
Those are the ones that have to change when the game updates.

On Linux, the game can't access the internet, so the plugin sends everything through `curl`. <br>
It also draws the song on the screen there, because the scripts don't run every frame.

</details>

## Thanks

- [VISE](https://github.com/letilav0/VISE), which the mod runs on.
- [phone-kit](https://github.com/dazacode/phone-kit), vise-trailer and Palmshift, for figuring out how to draw on the in-game phone.
- [Roboto](https://github.com/googlefonts/roboto-2), the font of the app and of the letters missing from the game's font.
- [JSON for Modern C++](https://github.com/nlohmann/json) and [doctest](https://github.com/doctest/doctest).

## Disclaimer

This is an independent project, with no ties to Last.fm, Rockstar Games or Take-Two Interactive, and none of them endorse or sponsor it. This repo has no game files. Grand Theft Auto is a trademark of Take-Two Interactive, and Last.fm and its logo are trademarks of Last.fm Ltd.

The [MIT license](LICENSE) covers the code, not the trademarks. The Linux plugin is built with a file from PengVIn, so as a whole it's under the [GPL, version 3 or later](src/linux/licenses/pengvin.txt).
