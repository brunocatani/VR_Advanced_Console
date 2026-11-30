#pragma once

#include "Panels.h"

#include <RPS_UI_Framework/Framework.h>

#include <cstdint>
#include <span>

/**
 * The console's panel with its on-screen keyboard. It draws on the render thread; the commands
 * it was given run on the game thread, in service().
 */
namespace advanced_console::panel
{
    struct KeyEvent
    {
        bool character{ false };  // code is a UTF-16 unit; otherwise a virtual key.
        std::uint32_t code{ 0 };
    };

    [[nodiscard]] panels::Callbacks mainCallbacks() noexcept;
    [[nodiscard]] panels::Callbacks keyboardCallbacks() noexcept;

    // Game thread. The pose's size is replaced by the one the panel was last left at.
    [[nodiscard]] bool open(rpsui::api::framework::PanelPose pose);
    void close() noexcept;
    [[nodiscard]] bool isOpen() noexcept;
    // Game thread: closes the panel as the player's close does, so Mods Config's menu comes back.
    void closeByPlayer() noexcept;
    // True once after the player closed the panel.
    [[nodiscard]] bool takeClosedByPlayer() noexcept;
    // Game thread, once per input frame: the keyboard panel, the physical keyboard's input, the
    // panel's buttons, the shortcuts file and the commands to run.
    void service(std::span<const KeyEvent> keys, bool keyboardHeld, bool windowFocused);
}
