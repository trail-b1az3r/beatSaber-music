# BeatSaberMusic

A Quest mod for Beat Saber **1.40.8**, **1.45.3** and **1.47.0** that finds the songs you finish on Apple Music and opens
them there, so you can play them on your own account and have them count in Replay.

> **It does not count Beat Saber plays automatically.** Apple has no way for a mod to report a play. A song counts
> only when Apple Music itself plays it, so you still have to press play. See [Why it works this way](#why-it-works-this-way).

## Status

All three versions build, and the song matching is tested. **The mod has not been run on a headset yet**, so these need checking:

- The button's position on the results screen
- That the Quest browser opens from inside the game, and what the game does while it's open
- That Apple Music plays full songs in the Quest browser

## What you need

- A Quest with modded Beat Saber 1.40.8, 1.45.3 or 1.47.0
- An Apple Music subscription

You don't need an Apple Developer account or a token.

## Install

1. Get the `.qmod` for your exact game version. Each build has them under **Actions** > the latest run > **Artifacts**
   (unzip the download first).
2. Add it with your mod manager, such as [ModsBeforeFriday](https://mbf.bsquest.xyz). It installs the other mods this one needs.

## Use

1. In the song list, open the **Apple Music** tab on the left.
2. Press **Sign in to Apple Music** and sign in on Apple's site. You should only need to do this once.
   The mod never sees your password.
3. If your Apple Music account isn't from the US, set your two-letter country code.
4. Finish a level, then press **Play on Apple Music** on the results screen and press play on the page that opens.

The tab also lists the last 10 songs you finished, so you can play them later. If no confident match was found, the button says
**Find on Apple Music** and opens a search instead. Songs you finish offline are looked up once you're back online.

## Why it works this way

- **Reporting plays:** Apple Music's API can't add to your listening history. Apple's own player does that when it plays a song.
- **Playing songs inside the game:** this needs a developer token from the paid Apple Developer Program.
- **Playing songs silently during a level:** Apple's
  [developer agreement](https://developer.apple.com/support/terms/apple-developer-program-license-agreement/) says users must
  start playback themselves and that Apple Music content can't be synchronized with other content.

## Privacy

Song titles, artists and your country code are sent to Apple's public search. Your history stays on the headset in
`/sdcard/ModData/com.beatgames.beatsaber/Mods/BeatSaberMusic/history.json`. Delete that file to clear it.

## Build

You need CMake, Ninja, the Android NDK and [QPM](https://github.com/QuestPackageManager/QPM.CLI/releases).
Beat Saber 1.47.0's libraries use version 2 of QPM, which is a separate program and can be installed alongside version 1.

| Beat Saber | QPM | NDK |
| --- | --- | --- |
| 1.40.8 | `qpm` 1.5.2 | r27c |
| 1.45.3 | `qpm` 1.5.2 | r29 |
| 1.47.0 | `qpm2` 2.0.0 | r30 |

```bash
ANDROID_NDK_HOME=/path/to/android-ndk-r30 scripts/build.sh 1.47.0
```

The song matching and history don't depend on the game, so you can test them on any computer:

```bash
cmake -G Ninja -S core -B build-core && cmake --build build-core && ctest --test-dir build-core --output-on-failure
```

| Folder | Contents |
| --- | --- |
| `core/` | Song matching and history, with tests |
| `src/`, `include/` | The mod itself. `compat.hpp` covers the differences between game versions |
| `targets/` | Dependencies and mod details for each game version |

This project is not affiliated with Apple, Beat Games or Meta.
