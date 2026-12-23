<div align="center">

<img src="images/icon.png" width="128" alt="">

# GTA VI Last.fm <br>

[![license](https://img.shields.io/badge/license-MIT-BA0000?labelColor=222224)](LICENSE)
![gta vi](https://img.shields.io/badge/GTA%20VI-1.0.2.1-BA0000?labelColor=222224)
[![vise](https://img.shields.io/badge/VISE-0.9.5%2B-BA0000?labelColor=222224)](https://github.com/letilav0/VISE)
[![downloads](https://img.shields.io/github/downloads/dumpsabfuck/gta6-lastfm/total?color=BA0000&labelColor=222224)](https://github.com/dumpsabfuck/gta6-lastfm/releases) <br>
![documentation](https://img.shields.io/badge/Documentation-222224)
[![english](https://img.shields.io/badge/-English-F0F0F0)](README.md)
[![português](https://img.shields.io/badge/-Português%20Brasileiro-F0F0F0)](README.br.md)

Scrobble the songs you hear in GTA VI: in the car, on the headphones or on a radio nearby! <br>
You connect your account and change the settings in an app on the in-game phone <br>
When a song starts, it shows up for a few seconds where the bank goes, and with the arrow it shows under your money. The radio tells how many scrobbles you have of it :)

<img src="images/app.png" width="300" alt="The app with a song playing: 51 scrobbles of this song">
<img src="images/app-signed-out.png" width="300" alt="The app before connecting an account">

</div>
<br>

## Installation

1. Install [VISE](https://github.com/letilav0/VISE#install-30-seconds) 0.9.5 or newer
2. Download [gta6-lastfm.zip](https://github.com/dumpsabfuck/gta6-lastfm/releases/latest/download/gta6-lastfm.zip)
3. Extract it into the folder where VISE is (the one with `vise.ini`). It should look something like this:

   ```
   📂 your game folder
   ├── vise.ini
   ├── 📂 packages
   │   └── 📂 lastfm
   ├── 📂 plugins
   └── 📂 scripts
   ```

4. Start the game, open the phone and go to the Last.fm app
5. Pick `Connect account` and approve it in the browser that opens
6. That's it, turn on a radio: in the car, on the headphones or near you :)

To update, extract the new ZIP over the old one. Your account and settings stay.

### Linux

1. Install PengVIn 0.3.1 or newer, and `curl`, `xdg-utils` and `g++` from your distro
2. In the PengVIn launcher, open `Mods`, choose your mods folder and install VISE in `Browse`. It has to be this one, from [pengvin-community-mods](https://git.gtahub.st/pengvin-community/pengvin-community-mods)
3. Download [gta6-lastfm-linux.zip](https://github.com/dumpsabfuck/gta6-lastfm/releases/latest/download/gta6-lastfm-linux.zip) and extract it into the same folder
4. Back in `Mods`, turn on Last.fm, and VISE if it's off
5. Go on from step 4 above :)

## Uninstall

Delete the `packages/lastfm` folder. To delete your account and settings too, delete `lastfm` and `lastfm.json` in `scripts/.data`.

On Linux, delete the `lastfm` folder in your mods folder. To delete your account and settings too, delete `.pengvin/data/lastfm` and `.pengvin/data/vise/scripts/.data/lastfm.json` there.

## FAQ

<details>
    <summary>
        <strong>When does a song count?</strong>
    </summary>

It's Last.fm's own rule: the song has to be longer than 30 seconds, and you have to hear half of it or 4 minutes, whichever comes first. Only what your character hears counts, on the car radio, on the headphones or on a radio nearby. Moving away stops the count, and coming back to the same song picks up where you left off.

In the app, you can choose what counts: the car radio, the headphones and the radios nearby.

</details>

<details>
    <summary>
        <strong>Does it work with mods that add stations?</strong>
    </summary>

Yes, but they don't count unless you turn on `Include mod stations` in the app. If the mod plays your Spotify, and your Spotify already scrobbles by itself, leave it off, or each song will count twice.

Mods that replace the songs of the game's own stations always count, because the mod can't tell them apart.

</details>

<details>
    <summary>
        <strong>What if I lose my connection?</strong>
    </summary>

The songs wait on your PC and go when it's back, even if you close the game. Last.fm only takes songs from the last two weeks.

</details>

<details>
    <summary>
        <strong>Where is my account stored?</strong>
    </summary>

In `scripts/.data/lastfm`. The mod never sees your password, only a key that Last.fm gives it, and that key is encrypted for your Windows user.

On Linux, it's in `.pengvin/data/lastfm/account`, in your mods folder, and the key is **not encrypted**: only your user can open the file, but any program you run can read it.

You can also take the access back [on Last.fm](https://www.last.fm/settings/applications).

</details>

<details>
    <summary>
        <strong>Can I change the language?</strong>
    </summary>

It follows the game's. The app is in English when the game is in Chinese, Japanese or Korean, but the radio and the notices are translated.

To fix a text, edit the files in [`i18n`](package/scripts/lib/i18n). To add a language, copy `en.luau`, translate it and list it in [`language.luau`](package/scripts/lib/language.luau).

</details>

<details>
    <summary>
        <strong>How do I build it?</strong>
    </summary>

You'll need Visual Studio 2022 with C++, CMake 3.25, Python 3 and a [Last.fm API key](https://www.last.fm/api/account/create):

```powershell
$env:LASTFM_API_KEY = "your key"
$env:LASTFM_API_SECRET = "your secret"
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release
cmake --install build --config Release --prefix "{GAME_FOLDER_PATH}"
```

On Linux, you'll need GCC 14, CMake 3.25 and the same key:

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
        <strong>What's going on under the hood?</strong>
    </summary>

The scripts in `package/scripts` draw what you see. Once a second, they ask the game what is playing and send it to the plugin made from the code in `src`:

- `listener.cpp` turns those samples into plays, following the song's own clock, so a paused song doesn't count.
- `catalog.cpp` finds each song on Last.fm. The game writes "TRAVIS SCOTT FT. PLAYBOI CARTI", and Last.fm has the song under a single artist, with the guest in the title or not. The version with the most listeners wins.
- `scrobbler.cpp` sends the plays. `worker.cpp` runs it on a thread of its own, so the network never holds the game.
- `world_radio.cpp` finds the speakers, boomboxes and cars playing around your character.
- `money_hud.cpp` finds the money on the HUD, and `hud_letters.cpp` draws the letters of the line under it from the font in your own game.
- Only `game.cpp`, `money_hud.cpp` and `world_radio.cpp` have addresses from the game. In a version they don't know, the plugin doesn't load and the mod stays quiet.
- `src/windows` and `src/linux` have what each system does its own way. On Linux, the game has no network, so the plugin sends everything through `curl`. It also draws the line on the HUD, because the scripts don't run in every frame there.

</details>

## Thanks

- [VISE](https://github.com/letilav0/VISE), which the mod runs on.
- [phone-kit](https://github.com/dazacode/phone-kit), vise-trailer and Palmshift, for working out how to draw on the in-game phone.
- [Roboto](https://github.com/googlefonts/roboto-2), the font of the app, and of the letters the game's own font lacks.
- [JSON for Modern C++](https://github.com/nlohmann/json) and [doctest](https://github.com/doctest/doctest).

## Disclaimer

This is an independent project, with no ties to Last.fm, Rockstar Games or Take-Two Interactive, and none of them back or sponsor it. This repo has no game files. Grand Theft Auto is a trademark of Take-Two Interactive, and Last.fm and its logo are trademarks of Last.fm Ltd. The [MIT license](LICENSE) covers the code, not those trademarks. The library for Linux is built with a file of PengVIn's, so as a whole it is under the [GPL, version 3 or later](src/linux/licenses/pengvin.txt).
