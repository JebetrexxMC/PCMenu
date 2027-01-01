# PCMenu

PC style pause / title / options menu for GTA San Andreas Android (AML mod).
Game builds: 2.00 armeabi-v7a (32-bit) and 2.10 arm64-v8a (64-bit).

## Variants

| File | What it is |
|------|------------|
| `libPCMenu32.so` / `libPCMenu64.so` | PC menu with the opaque PC backdrop |
| `libPCMenuT32.so` / `libPCMenuT64.so` | PC menu (Transparent): the paused game shows, blurred and darkened, behind the menu (Android port of the idea of [III.VC.SA.TransparentMenu](https://github.com/ThirtyFoxMCx00E1/III.VC.SA.TransparentMenu)) |

Install one variant only. Both share the AML GUID `net.gtasa.pcmenu`, so AML loads just one of them.

## Install

1. Install [AndroidModLoader](https://github.com/ThirtyFoxMCx00E1/AndroidModLoader).
2. Copy the `.so` for your game (32 or 64-bit, normal or `T`) into `Android/data/com.rockstargames.gtasa/mods/`.
3. Copy the `TYFMC` folder (from `assets/`) into `Android/data/com.rockstargames.gtasa/files/`
   (so you get `files/TYFMC/PCMenu/...`).
4. Settings: `files/TYFMC/TYFMC.PCMENU.ini`. An old `files/PCMenu/pcmenu.ini` is copied there once, and an old
   `files/PCMenu/` folder is still used if `files/TYFMC/PCMenu/` does not exist.

## New in 1.4.2
- Gang territories on the map: the game only draws the coloured territory boxes while gang wars are active (`CGangWars::bGangWarsActive`) and with the colours stored when the save was loaded, so saves changed by CLEO scripts / save editors showed none. In the map the boxes are now drawn from the live gang strengths (Ballas purple, Grove green, Vagos yellow, mixed like the game, zones under attack still flash). ini `GangTerritories=1` (0 = stock). The HUD radar is unchanged.

## New in 1.4.1
- PC map: the whole map fits inside the PC frame. Before, the game stopped scrolling at the screen corner, so the top and left of the map were hidden under the frame; now every edge scrolls up to the frame and tap targets stay correct (ini `MapFitFrame=1`, 0 = stock limits).
- Transparent version: the copy of the game frame is dropped when a game loads or starts and made again (with a new texture) only after half a second of normal gameplay; it is only taken inside a real camera update; "PLEASE WAIT" is always opaque. This fixes the crashes and the loading screens that never finished.
- Crash fix (device crash log, SIGSEGV in `_rwOpenGLRasterSetImage` from the HUD): the achievement icon atlas was 1024 x 640; the phone's GL raster rounds it up to 1024 x 1024 and copied rows past the end of the picture. The atlas is now 1024 x 1024 (`pc/achievements/icons.png`, replace the old file), and every PNG whose texture comes out bigger than the picture is padded first instead of crashing.
- Achievements: never load textures or check rules from the HUD while a game is loading.

## New in 1.4.0

- Achievements: the 34 Definitive Edition achievements (port of the PC mod
  [AchievementsSA 1.2.0, Steam edition by Cascavel](https://libertycity.net/files/gta-san-andreas/238929-achievementssa.html)),
  with the same names, descriptions and unlock rules.
  - ACHIEVEMENTS is in the pause menu right after STATS (PC: Main Menu > Stats > Achievements) and in the title menu.
    The page looks like the PC one: title top left, "unlocked / 34" top right, icon + name + description rows, scroll bar, BACK.
  - When one is earned, an "Achievement Unlocked" popup (icon, name, description) shows at the top of the screen for 5 seconds.
  - Story / stat achievements unlock as soon as a save that already has them is loaded; one-off moments (a casino win,
    a Pay 'n' Spray escape, a perfect dance...) have to happen while PCMenu is running.
  - Unlocks are global (all saves) and kept in `PCMenu/achievements.txt`; delete it to lock them all again.
  - The Definitive Edition achievement icons are included (`PCMenu/pc/achievements/icons.png`); an `achievements.txd`
    from the PC mod in the same folder also works if icons.png is removed.
  - `Achievements=0` in the ini switches it all off.
- Fix: in a long list (Mods / Achievements) the controller selection no longer jumps back to the top every frame.

## New in 1.3.9

- PC map: the place name (area / zone) shown while your finger is on the map is now drawn inside the bottom right
  corner of the PC map frame, instead of at the bottom right of the whole screen outside the frame.

## New in 1.3.8

- The PC map legend now uses the game's real legend: the list the game builds while drawing the map blips is taken
  over and shown in the PC panel, so the game's own strip (icons and names at the bottom left) is no longer drawn
  under the PC map and the two can't get out of sync.
- More entries: besides the blips on screen, every active blip on the whole map is listed (mission targets, contacts,
  friends, threats, destination), like the PC. With more than 26 entries the panel uses three columns.

## New in 1.3.7

- PC Map Legend on the PC map screen: double tap inside the map to show it, double tap again to hide it. Like the PC
  (key L): a dark panel with "Map Legend" and, in two columns, the icon and name of every kind of blip on the map
  (safe house, race, Pay 'n' Spray, shops, property, player target, player position ...). The names are the game's own
  texts, so they follow the game's language. The game's own legend strip at the bottom left of the map is no longer
  drawn under the PC map (it moved into the panel). The second tap of a double tap does not reach the map, so it sets no
  target; dragging and pinching work as before. The help at the bottom right shows `DOUBLE TAP - LEGEND`.
- ini: `MapLegend=1` (0 = off, the game's strip stays).

## New in 1.3.6

- Colour codes in menu texts: `~b~`, `~r~`, `~g~`, `~y~`, `~p~`, `~o~`, `~l~` switch the letter colour, `~w~` / `~s~` go back to the menu
  colour, `~h~` brightens. The codes are no longer shown as text (for example `~B~` in front of a mod's name in Mods settings).
- SkyGFX Extended (ZyZz, `libSkyGfxExtended.so`, 64-bit): its **SkyGFX Settings** row shows in Options > Display when the mod is in `mods/`,
  and its pages (config slot, on/off options, sliders, sub pages) open as PC pages. Changes are applied and saved by the mod itself.
  Without the mod nothing changes. An unknown build of the mod is logged and left out instead of being guessed at.
- Full Menu Background Image: `FullBackground=1` makes the menu picture fill the screen (`FullBackgroundDim` keeps the text readable).
- Transparent menu (T build), reworked after Transparent Menu V5: the game frame is kept small (`CaptureDivider=4`), copied every 8th
  frame and blurred in 4 passes instead of 12, which removes most of the lag. New options `MenuTransparency`, `MenuBlur`,
  `MapTransparency`, `NoMenuBorderOnMap` (the V5 names `SetMenuTransparency` / `SetMenuBlur` / `SetMapTransparency` work too).
- Menu font options: `FontColorMultiplier=R,G,B`, `FontBorder` (outline thickness) and `FontBorderColor=R,G,B,A`.

## New in 1.3.5

- MAP (pause menu) is the PC map screen now: the map sits in a grey frame on black, BACK bottom left (light blue, like the PC), and the controls bottom right (DRAG - SCROLL, PINCH - ZOOM, TAP - TARGET, BACK KEY - BACK), measured on the PC screenshot `av5KUCQ.png`. The map itself is still the game's own map (scrolling, zoom, target and blips work as before). Only a finger that goes down inside the frame reaches the map, so the stock map buttons under the black border can no longer fire; tap BACK (or the Android back key) to return to the pause menu with MAP selected. `PCMap=0` in the ini brings back the plain stock map.
- The MULTIPLAYER button is removed from the title (main) menu. `MultiplayerButton` in the ini is ignored.

## New in 1.3.4

- Loading screen like the PC game: the "Grand Theft Auto San Andreas" logo is no longer part of the pictures (it was baked in at 57% of the picture height, so on a phone it filled ~63% of the screen and the loading bar ran over "San Andreas"). The 24 `mobilesc*.png` pictures now come without it, and the logo is its own layer (`pc/lds/pclogo.png`), drawn bottom left at 34% of the screen height with the loading bar right under it, as wide as the logo (as in the PC screenshot `ymzwv4wpd8p81.jpg`).
- `LogoHeight=0.34` in the ini sets the logo size; `LogoHeight=0` switches the separate logo off (for your own pictures that already have a logo).
- The vignette (darker edges / bottom) over the pictures was removed.

## New in 1.3.3

- Fixed: the crash while a saved / new game loads (SIGSEGV in `OS_FileGetPosition`, called from `CFileMgr::ReadLine` <- `CFileLoader::LoadLine` <- `CFileLoader::LoadScene` <- `CFileLoader::LoadLevel("gta.dat")`). A map or data file that gta.dat lists but that is not on the device (in the reported log `data\maps\custom.ipl`) gave a NULL file handle that the game reads without checking. PCMenu now logs `data file missing: "..."` and reads such a file as empty, so the game keeps loading. `FileGuard=0` in the ini switches this off.

## New in 1.3.2

- RESUME / LOAD GAME / NEW GAME: the PC loading screen is there at once. 1.3.1 drew black, then faded the picture in late, because the pictures were only read when the loading had already started. Now the next loading screen's pictures are loaded ahead, one per frame, while the title / pause menu is open, and the picture shows at full brightness from the first frame (the crossfade between pictures stays).
- Crash when the game loads (SIGSEGV in `OS_FileGetPosition` with a NULL file, during `CFileMgr::ReadLine` of `data\maps\custom.ipl`): PCMenu no longer reads any file inside `CLoadingScreen::DisplayPCScreen`, i.e. never while the game is loading the level through the same RenderWare file layer. A loading screen that starts with nothing ready loads its pictures in `DoPCScreenChange`, before the game opens its files. The `Shutdown` hook was dropped.
- The GAMEPLAY TIP and the loading step / percent texts were removed (the loading bar stays). `LoadingText` in the ini is no longer used.
- STATS and BRIEF are PC menu pages now (they were the stock mobile screens). Stats: the categories (Player, Money, Weapons, Crimes, Gangs, Achievements, Mission, Misc) on the left, the stat lines on the right with the name left and the value or bar right, the criminal rating below, drag (or pad left / right) to scroll. Brief: the last 20 mission and help messages, oldest at the top and the newest (highlighted) at the bottom, where the page opens, drag (or pad up / down) to scroll. Both read the game's own data (`CStats::ConstructStatLine`, `CMessages::PreviousBriefs`), reverse engineered from `StatsScreen::Render` / `BriefScreen::Render`. If a function is missing in a game build, the stock screen stays.

## New in 1.3.1

- Fixed: the PC loading screen never showed on the 64-bit game (2.10), with or without other mods. Reverse engineered from
  the 2.10 arm64 `libGTASA.so`: `CLoadingScreen::Init` is never called by the game (it has no PLT slot and no caller; it is
  inlined away) and `RenderSplash` loads the stock splashes by itself. PCMenu prepared its pictures only in its `Init` hook,
  so nothing was ever prepared and the stock screen stayed. The pictures are now prepared at the start of
  `CLoadingScreen::DoPCScreenChange` / `CLoadingScreen::DisplayPCScreen` (where 2.10 really starts and draws every loading
  frame, on the game thread, before the game's camera update), and `CLoadingScreen::Shutdown` marks the end so the next
  loading screen gets fresh pictures. `Init` is still hooked for builds that call it.
- The very first loading screen (game start, before any menu frame) also loads the PC fonts, so its tip and loading text show.
- Mod compatibility (checked against JPatch, CheatMenu, ZyZModLoader, AdjustableEditor, SimcadeCam, UnifiedButtonTweaks and
  others in a 33-mod 64-bit set): none of them patches `RenderSplash`, `RenderLoadingBar`, `DisplayPCScreen` or
  `DoPCScreenChange`. JPatch `MaxLoadingScreens` only changes `LoadSplashes` (the stock pictures), ZyZModLoader calls
  `DisplayPCScreen` while it loads mod files (that now shows the PC loading screen too).

## New in 1.3.0

- Arabic harakat (fatha, damma, kasra, sukun, shadda, tanween and the dagger alef) are drawn over or under their
  letter, stacked when there are two (for example shadda + fatha). Letters keep joining around them. The Arabic font
  atlases (`bank_ar`, `beck_ar`) now also hold the marks; an older atlas just skips them.
- Mod sliders made with SAUtils that show their own value text (for example VehDeform's `CUSTOM`, `6000`, `0.70`)
  now show that text instead of a percentage. Settings ids up to 1199 are read (SAUtils allows 1200).
- Auto translation: the page title and the mod tab names follow the language. When you switch languages, the open
  page and every mod tab are translated at once, and new tab pages are translated when they open.

## New in 1.2.9

- Works with the MP neon main menu (MP 4.13.25 or newer, `ServerBrowserMode=neon` in `TYFMC.MP.ini`). MP's API v3 says
  when its neon menu owns the title screen, and PCMenu then leaves the title screen alone. The pause menu, Options and the
  PC loading screen stay PCMenu's. With `ServerBrowserMode=mp` or `default` nothing changes.
- MP 4.13.25 no longer hooks the loading screen while PCMenu is installed (both mods patched the same loading screen
  functions), and hooks `MobileMenu::Render` through its `.got.plt` slot like PCMenu, so the two chain cleanly.

## New in 1.2.8

- Fixed: the PC loading screen never showed (RESUME, NEW GAME / START and the title Multiplayer load). `CLoadingScreen::Init` has no PLT slot in the game, and the 64 bit game calls `RenderSplash` / `RenderLoadingBar` directly, so with `InlineHookFallback=0` the PC loading screen was switched off. The loading screen functions are now always hooked inline (PLT as the fallback).
- The PC loading screen is drawn once more in the loading bar hook (the last draw of the frame), so another loading screen mod can no longer cover it. If another loading screen mod is installed, remove it to avoid two screens fighting.

## New in 1.2.7

- MULTIPLAYER is on the title (main) menu only. The pause menu no longer has it.

## New in 1.2.6

- Fixed: no PC loading screen after RESUME / START (a save slot) on the title menu. That is the game's first loading
  screen, which starts as the legal screen, and PCMenu prepared nothing for it. Now the PC screen fades in right after
  the legal text.
- MULTIPLAYER loads use the PC loading screen too (MP 4.13.12 leaves the loading screen to PCMenu while it is on;
  interface `PCMenuLoading`), with "LOADING WORLD / CONNECTING TO MULTIPLAYER / READY".

## New in 1.2.5

- Fixed: MULTIPLAYER said "MULTIPLAYER NOT AVAILABLE" with the MP mod installed. PCMenu now also finds MP through its
  `MP_GetMultiplayerApi` export (any loaded `lib*MP*.so`), and says "UPDATE THE MP MOD" when MP is too old or
  "MULTIPLAYER IS STILL LOADING" instead. The button is dimmed only when no MP mod is loaded. Use MP 4.13.11 or newer.

## New in 1.2.4

- MULTIPLAYER button under START GAME / START NEW GAME. It opens the MP mod server list (MP 4.13.10 or newer,
  `libMP` in `mods/`). Without MP it is drawn dimmed and says "MULTIPLAYER NOT AVAILABLE". `MultiplayerButton=0` hides it.
- Files moved to `files/TYFMC/PCMenu/` and `files/TYFMC/TYFMC.PCMENU.ini`.
- Loading screen in the Rust style: the original mobile pictures (`mobilesc*`) cycle full screen, a white progress bar
  with a black outline at the bottom left, the gameplay tip (red (!) heading, grey text) and the status with the
  percent at the bottom right (`LoadingText=1`).

## Custom arrow (1.2.3)

- Put your own cursor in `files/TYFMC/PCMenu/pc/images/arrow_custom.png`. It wins over `arrow.png`, and no PCMenu package
  ships that file, so updates or copying the `PCMenu` folder again never overwrite your arrow (they do overwrite `arrow.png`).
- Any size or shape works: the picture is drawn whole with its own proportions (only the stock 64x128 `arrow.png` uses the old crop).
- Changes show up while the game runs: the file is checked twice a second and reloaded when it changes; delete
  `arrow_custom.png` to go back to the stock arrow.
- Save it as an 8-bit RGBA PNG without interlacing (a JPG/WEBP renamed to `.png`, 16-bit or interlaced PNGs are refused
  and logged; then the stock arrow stays).

## Features (1.2.0)

- Language system: every text, including options other mods add, goes through one translator:
  your own `PCMenu/lang/<fr|de|it|es|id|ar>.txt` (ENGLISH=TRANSLATION), then the built-in dictionary
  (`source/tools/pcdict.txt`, 330+ entries, EN/FR/DE/IT/ES/ID/AR), then patterns (`ENABLE %s`, `%s VOLUME`, ...),
  then word by word. Untranslated texts are logged to `PCMenu/lang_missing.txt` (`LangMissingLog=1`).
- Controller support: D-pad / stick up and down select, left and right change toggles and sliders,
  A / Enter accepts, B / Back goes back. Hold to repeat. `Controller=1`.
- Transparent backdrop (T build): the game frame is copied from `CHud::Draw` while you play
  (`RwRasterPushContext` + `RwRasterRenderFast`), then drawn blurred under the menu. The title menu stays opaque.
- PC style loading screen: cycles `PCMenu/pc/lds/mobilesc0.png` .. `mobilesc27.png` (missing numbers are skipped)
  with a crossfade, plus the PC style progress bar: a thin grey bar with a black outline just under the "San Andreas" logo (no text, no background strip).
  The picture is framed like the PC game (`SplashFit=PC`; `Fit` / `Fill` also available). All pictures are prepared on the
  main thread before loading starts (`SplashPreload`, default 3); the loading thread only draws, which fixes the freeze after New Game / Load Game.
  The title "Grand Theft Auto San Andreas" in the pictures is at the PC position and size (bottom left, right above the bar);
  the pictures were made with `source/tools/pc_title.py` from the untouched mobile ones in `source/tools/lds_original/`.
  Options: `LoadingScreen`, `SplashFirst`, `SplashLast`, `SplashSeconds`, `Order`, `ProgressBar`, `LoadingMusic`.

## Build

```sh
cd source
ndk-build NDK_PROJECT_PATH=. APP_BUILD_SCRIPT=jni/Android.mk NDK_APPLICATION_MK=jni/Application.mk -j8
# -> libs/armeabi-v7a/libPCMenu32.so, libPCMenuT32.so, libs/arm64-v8a/libPCMenu64.so, libPCMenuT64.so
```

After editing `source/tools/pcdict.txt` run `python3 tools/gen_dict.py` (regenerates `jni/pcdict.h`).

Host test (fake game, 64-bit layout): `cd source/hosttest && PCM_DIR=$PWD/../../assets/TYFMC/PCMenu/ ./run.sh`
