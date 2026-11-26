# AGENTS.md — VR Advanced Console

VR Advanced Console shows the game console's output on an RPS UI panel, runs commands and has the player's own shortcut buttons. It opens from a Quick Launch button of Mods Config FO4 VR, or the Open button of its own page there (`data/mod/ModsConfigFO4/Config/VR_Advanced_Console/spec.json`, deployed with the DLL); both run the client function `open`.

## Layout

- `src/game/`: the console's output capture, running commands, the selected reference and the shortcuts file (`ConsoleService`, `ConsoleShortcuts`). It draws nothing and includes no UI code, so another UI can be put over it.
- `src/panel/`: the panel. `ConsolePanel` and `ConsoleView` draw and collect what was typed and clicked; `Panels` registers with RPS UI Framework; `OnScreenKeyboard` and `TextLine` are the keyboard and the command line; `Style` is the RPS UI theme.
- `src/Host.*`: opening and closing, from RPS UI's input callback. `src/ModsConfig.*`: the Quick Launch entry and its function `open`.
- `preview/`: `AdvancedConsolePreview.exe`, the panel on the desktop; `--capture <folder>` saves it as PNG.
- `external/ModsConfigFO4/`: Mods Config FO4 VR's client header, copied as is and never edited (`ORIGIN.txt`).
- `tests/`: targeted tests.

## Build and tests

- Build and deploy: `cmake --preset custom-fast`, then `cmake --build build-fast --config Release`. Deploys `VR_Advanced_Console.dll` and its PDB to `F4SE/Plugins` under the mod folder set by `COPY_PLUGIN_BASE_PATH` in `CMakeUserPresets.json`.
- Tests: `cmake --build build-fast --config Release --target build_tests`, then `ctest --test-dir build-fast -C Release --output-on-failure`.
- Runtime identity: DLL and F4SE registration `VR_Advanced_Console`; Mods Config client name `VR_Advanced_Console`; log `Documents\My Games\Fallout4VR\F4SE\VR_Advanced_Console.log`; shortcuts `Documents\My Games\Fallout4VR\Mods_Config\VR_Advanced_Console\ConsoleCommands.ini`.

## What it does not own

RPS UI Framework owns the panels' rendering, the pointer, the theme and keyboard capture; this mod uses its public headers only. Mods Config FO4 VR owns its menu.

## Invariants

- The output capture replaces one engine call and chains to its target, which may be another mod's. It is installed at plugin load only when the bytes around the call are the expected ones; otherwise the panel says that output is unavailable and commands still run.
- A command with `%` is refused: the engine uses the command as a format string when it echoes it.
- Commands run on the game thread, outside the panel mutex. A command given as the panel closes is not run later.
- The player's shortcuts file is created or copied once and never written again.
- The panel opens only inside an RPS UI input callback whose frame is ready, so it is never asked for while Mods Config's menu still has the controllers. Mods Config is shown again only after the player closed the panel, or when the panel did not open; `restoreMenu` does nothing to a menu that is not minimized.
- Without RPS UI Framework the Quick Launch button says so; without Mods Config FO4 VR nothing opens the panel.
