# VR Advanced Console

VR Advanced Console is a Fallout 4 VR mod that puts the game's console on a panel in the world: its output, a command line with an on-screen keyboard, and your own shortcut buttons.

It began as the Console of RobCo PALM's menu and is now an independent mod. It no longer needs RobCo PALM: it opens from Mods Config FO4 VR.

## Features

- Everything the console prints, also while the game's own console has never been opened.
- A command line for the on-screen keyboard and your own, with its history.
- Shortcut buttons you write, each running one or more commands.
- The reference the console has selected.
- Carry the panel with grip, resize it at its edges, and draw it with your RPS UI theme.

## Requirements

Fallout 4 VR, F4SEVR, [RPS UI Framework](https://github.com/brunocatani/RPS_UI_Framework) 2.0 or newer, and [Mods Config FO4 VR](https://github.com/ArthurHub/F4VR-Mods-Config), which opens it.

## Using it

Open Mods Config FO4 VR and press **Open** beside **VR Advanced Console** in the Quick Launch section of its front page, or on VR Advanced Console's page in its list of mods. Mods Config steps aside while the panel is open and comes back once you close it. A grip tap closes the panel. While it is open your keyboard types into the command line and the game gets no keys from it; the game window must have focus on your PC. Commands cannot contain `%`.

## Shortcut buttons

The buttons are in `Documents\My Games\Fallout4VR\Mods_Config\VR_Advanced_Console\ConsoleCommands.ini`. Each `[Label]` is a button, and each line under it is one command, run in order. The file is read as the panel opens and by **Reload**. The first time, the mod copies the file you had for RPS UI Framework's or RobCo PALM's console, or writes a short one.

## Building

The build needs CommonLibF4VR, RPS UI Framework's checkout (`RPSUI_INCLUDE_DIR`) and Dear ImGui's (`IMGUI_DIR`), vcpkg at `VCPKG_ROOT`, and your local paths in `CMakeUserPresets.json`, copied from `CMakeUserPresets.json.template`.

```powershell
cmake --preset custom-fast
cmake --build build-fast --config Release
cmake --build build-fast --config Release --target build_tests
ctest --test-dir build-fast -C Release --output-on-failure
```

`AdvancedConsolePreview.exe` shows the panel on the desktop, without the game. It does not validate VR input or stereo presentation.

## License

GNU General Public License version 3 or later (`GPL-3.0-or-later`). See [COPYRIGHT](COPYRIGHT) and [LICENSE](LICENSE). Third-party components retain their licenses; their notices are in [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).
