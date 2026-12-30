# Changelog

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project follows [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added

- Screens in the app: the home shows what's playing and opens `Scrobble`, `On-screen alerts` and `Account`.
- Without an account, the app explains what Last.fm is, what scrobbling is and what the app does, along a line that fills up until the song counts.
- On Windows, your Last.fm photo in the app. A GIF moves, unless it's too big.
- Three levels for `Radios nearby`: `All`, the default, counts even the quietest ones; `Close` only the radios you hear well; `Next to you` only the ones right next to you.
- A bar under the song that fills up until it scrobbles.
- At home, the song is in the middle of the screen, and the buttons are at the bottom. On Windows, the album cover shows above it, and each one is downloaded only once.
- `On-screen alerts` shows how each alert looks in the game. On Windows, in the game's own letters.

### Changed

- New names in the app: `Send to Last.fm` is now `Scrobble`, `Include mod stations` is now `Pirate radio stations` and `Connect account` is now `Connect last.fm`.
- A line under each switch says what it's about.
- Back returns to the home before it closes the app.
- Of the radios nearby, the one you hear the loudest counts, and no longer the closest. Loud ones count from farther away, up to 25 meters.

### Fixed

- A shop's music no longer scrobbles from the street after you stop hearing it.
- The app no longer goes missing from the phone on some launches. When VISE can't show its icon, it shows with one of the game's.

## [1.4.0] - 2026-12-26

### Added

- A switch in the app for the song's name on the HUD when it starts. With it off, it still shows when you press down on the D-pad.
- An alert in the app when there's a new version. Pick it to open the download page in your PC's browser. The mod asks GitHub when the game starts.

### Fixed

- The app, the alerts and the song's name on the HUD now work in the Tequila and larp-more-better engines.

### Changed

- New layout in the app, with separate groups for what goes to Last.fm and for the on-screen alerts.
- Without an account, the app hides the switches, which have nothing to do until you connect.
- Clearer names for the switches: `Scrobble alerts` is now `When it goes to Last.fm`.
- On Windows, the mod now needs VISE 1.0.0 or newer.

### Removed

- The scrobble count for the session, in the app.

## [1.3.1] - 2026-12-25

### Fixed

- Pressing down on the D-pad now shows the song's name under whatever money the game shows, even before you have a bank account.
- The song's name no longer blinks when your money comes or goes while a new song is showing.
- The song's name no longer shows up in another font in some launches.

### Changed

- Your money showing by itself, like in stores, no longer brings the song's name. Press down on the D-pad to see it.

## [1.3.0] - 2026-12-22

### Added

- Linux support, through PengVIn. It needs VISE from pengvin-community-mods.

### Fixed

- The song's name on the HUD now turns grey in stores, like its icon.

## [1.2.0] - 2026-12-21

### Added

- The song's name on the HUD, for a few seconds when it starts.
- The song's name under your money, when you press down on the D-pad.
- A ring around the icon that fills up until the song scrobbles.

## [1.1.0] - 2026-12-21

### Added

- Scrobbles from radios nearby: speakers, boomboxes and other cars.
- Separate switches in the app for `Car radio`, `Headphones` and `Radios nearby`.

### Removed

- The single switch for scrobbling. If you had it off, the new ones start off too.

## [1.0.0] - 2026-12-21

### Added

- Scrobbles from the car radio and the headphones.
- The song on your Last.fm profile while it plays.
- A Last.fm app on the in-game phone, to connect your account and change the settings.
- How many scrobbles you have of the song, on the radio menu.
- An alert when a song scrobbles.
- Support for stations from other mods, off by default.
- Support for 13 languages.
