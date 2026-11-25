#pragma once

#include "ConsoleShortcuts.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// The game console's output and command queue, without its menu.
namespace advanced_console::console
{
    // The engine passes a typed command to its print function as the format string
    // when it echoes it (0x1412DC460 calls 0x1412E3E50 with the command as format), so
    // a % specifier would read unrelated registers as arguments and can crash the game.
    [[nodiscard]] constexpr bool commandIsSafe(std::string_view command) noexcept
    {
        return command.find('%') == std::string_view::npos;
    }

    // Plugin load, before the engine prints anything. Fails closed and logs when the
    // call site is not the expected code; the panel then reports no output.
    bool installCapture() noexcept;
    [[nodiscard]] bool captureInstalled() noexcept;
    // Any thread. Appends the UTF-8 lines printed since the last call; the oldest are
    // dropped past a fixed limit while nobody reads them.
    void takeLines(std::vector<std::string>& output);
    // Game thread. Queues a UTF-8 command as if typed into the console, so it runs on
    // a later frame and handles `;` chains and commands that load or quit.
    void run(const std::string& command);
    // Game thread. The form ID of the console's selected reference.
    [[nodiscard]] std::optional<std::uint32_t> selectedReference();

    struct ShortcutFile
    {
        std::vector<ConsoleShortcut> shortcuts;
        // Shown on the panel when the file gives no buttons.
        std::string problem;
    };
    // Game thread, as the panel opens and on Reload only (file I/O). Reads
    // Mods_Config/VR_Advanced_Console/ConsoleCommands.ini. When it does not exist, the player's
    // file from RPS UI Framework or RobCo PALM is copied, or the default list is written. The preview build returns a fixture and touches no file.
    [[nodiscard]] ShortcutFile loadShortcuts();
}
