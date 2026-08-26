# Leetspeak

SKSE plugin that rewrites the game's interface text in leetspeak.

## Settings

`Leetspeak.ini`, next to the DLL in `SKSE/Plugins`.

```
Level = Off | Light | Full
SkipMenus = RaceSex Menu, ScreenArcherMenu
```

`Light` substitutes only a, e and o. `Full` also adds b, c, g, i, l, q, s, t, x and z.

`SkipMenus` lists menus left untouched while they are open. Some interfaces feed the text they display back into the game, so rewriting it breaks them. RaceMenu, for example, looks up presets by the name shown in the list.

To add one, open the menu that misbehaves and read its name from `Leetspeak.log` in `Documents/My Games/<game>/SKSE`. Every menu is logged the first time it opens.

Accented Latin letters fold to their base letter, so `é` becomes `3`. Other scripts are left untouched.

## How it works

Interface text goes through the Scaleform translator, so the plugin hooks it and calls the previous translator first, placing itself after any other translation plugin. Subtitles are rewritten in `SubtitleManager`'s array instead, so mods drawing their own subtitles are covered as well. Book text is rewritten as the book menu receives it.

Substitutions are one-to-one, so the text keeps its length and running the plugin twice changes nothing.

## Compatibility

Works alongside SkyUI, translation plugins such as ScaleformTranslationPP, and FloatingSubtitles. Infinity UI mods are supported as well, including Compass Navigation Overhaul.

Some custom SWFs assign their text in a way the translator never sees. Dragon's Eye Minimap's location title is one of those.

Currently n0t c0mp4tibl3 with Oblivion Interaction Icons.

## Building

Needs Visual Studio 2022 and vcpkg with `VCPKG_ROOT` set. CommonLibSSE-NG is a git submodule under `extern/`; clone with `--recursive`, or run `git submodule update --init` after a plain clone.

From an **x64 Native Tools Command Prompt for VS 2022**:

```
cmake --preset release
cmake --build build/release
```

Set `SKYRIM_MODS_FOLDER` to deploy after a build.

## License

[GPL-3.0-or-later](LICENSE) WITH [Modding Exception AND GPL-3.0 Linking Exception (with Corresponding Source)](EXCEPTIONS.md).
