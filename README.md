# Elden Ring Nightreign Disable Vignette

[![Download](https://img.shields.io/github/v/release/metankus/elden-ring-nightreign-disable-vignette?label=download&style=flat-square)](https://github.com/metankus/elden-ring-nightreign-disable-vignette/releases/latest) [![Downloads](https://img.shields.io/github/downloads/metankus/elden-ring-nightreign-disable-vignette/total?style=flat-square)](https://github.com/metankus/elden-ring-nightreign-disable-vignette/releases)

Removes the **vignette (darkened screen corners) in Elden Ring Nightreign** on PC. A small plugin for the me3 mod loader, made for game version 1.03.3; Ctrl+F9 switches the vignette back on and off while you play. Use it instead of the older DisableVignette.dll, which shows a message box with "Title" and "Hello" on this game version.

**[Download the latest version](https://github.com/metankus/elden-ring-nightreign-disable-vignette/releases/latest)** (the `.zip` under Assets) and add the DLL to your me3 profile. Details below.

## What it does

- Sets the strength of the game's vignette effect to 0. All other picture
  settings stay as they are.
- Ctrl+F9 switches the vignette back on and off while you play, so you can
  compare (high beep = removed, low beep = back).
- If a game update moves the code the mod needs, it changes nothing and writes
  a line to its log. There are no message boxes.
- Cost: none in the game's own frame time; one instruction is replaced.

## Installation

You need the me3 mod loader (https://github.com/garyttierney/me3) and a .me3
profile that you start the game with. me3 starts the game without Easy
Anti-Cheat; never load this mod into a game that runs with Easy Anti-Cheat.

1. Put NightreignNoVignette.dll into a folder, for example next to your .me3
   profile.
2. Open the .me3 profile in a text editor and add these lines at the end (the
   path is relative to the profile):

```
[[natives]]
path = 'NightreignNoVignette.dll'
```

3. The mod was tested with disable_arxan = true at the top of the profile; use
   the same setting.
4. Start the game. NightreignNoVignette.log next to the DLL should say
   "vignette removed at nightreign.exe+0x1d6a2f3: ok".

If the profile already loads DisableVignette.dll, replace that entry. On game
version 1.03.3 that older plugin shows a message box with the title "Title" and
the text "Hello", because one of the places it changes has moved.

## Uninstall

Remove the two lines from the .me3 profile and delete the DLL and its log. No
game files or saves are changed.

## Compatibility

- Made for the Steam version 1.03.3 (build 22818764), me3 0.13.0, Windows 11.
  Tested together with mods for field of view, FPS limit, aspect ratio and
  chromatic aberration.
- How it was tested: the game's own function was run with and without the
  change and only the vignette strength differed; in the real game the mod
  loaded and applied the change without errors in a short session. Longer play
  is untested.
- Other game versions, Linux and Steam Deck: untested.

## How it works

Once per frame the engine copies its tone-map settings to the renderer. The mod
finds that code by a unique byte pattern and replaces the instruction that
loads the vignette strength with one that loads 0, which is also the engine's
default value.

The full source code is in this repository. Run build.bat (Visual Studio 2022
Build Tools, C++ x64).

## Changes

### 1.0.0

- First version.

## More mods

Other ultrawide fixes and mods: [metankus/Mods](https://github.com/metankus/Mods).
