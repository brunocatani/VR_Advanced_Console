#include "PCH.h"

#include "ConsolePanel.h"

#include "../game/ConsoleService.h"
#include "ConsoleView.h"
#include "OnScreenKeyboard.h"
#include "Style.h"

#include <RPS_UI_Framework/ImGuiBuild.h>
#include <imgui.h>
#include <imgui_internal.h>

namespace advanced_console::panel
{
    namespace
    {
        namespace fw = rpsui::api::framework;
        using style::Font;
        using style::FontRole;

        // The panel mutex: the view and the keyboard.
        std::mutex s_mutex;
        ConsoleView s_view;
        OnScreenKeyboard s_keyboard;

        std::atomic_bool s_open{ false };
        std::atomic_bool s_closedByPlayer{ false };
        // The player's width, kept while the game runs; 0 until the panel was first shown, so it first
        // opens at the opening pose's width.
        std::atomic<float> s_size{ 0.0f };
        std::atomic_bool s_keyboardHeld{ false };
        std::atomic_bool s_windowFocused{ false };
        std::atomic_uint32_t s_selectedReference{ 0 };

        // What the panel was asked, by the render thread for the game thread.
        std::atomic_bool s_closeAsked{ false };
        std::atomic_bool s_resetAsked{ false };
        std::atomic_bool s_workPending{ false };  // Commands to run, or the shortcuts to read again.

        // Game thread only.
        std::uint32_t s_selectionAge = 0;
        bool s_loadShortcuts = false;

        [[nodiscard]] ImU32 packed(const ImVec4& color) noexcept { return ImGui::ColorConvertFloat4ToU32(color); }

        void drawTopBar()
        {
            const auto origin = ImGui::GetWindowPos();
            const float width = ImGui::GetWindowWidth();
            ImGui::GetWindowDrawList()->AddLine({ origin.x, origin.y + 94 }, { origin.x + width, origin.y + 94 }, packed(style::muted(0.24f)));
            ImGui::SetCursorPos({ 28, 30 });
            {
                Font font(FontRole::Strong, 30);
                ImGui::TextUnformatted("VR Advanced Console");
            }
            ImGui::SetCursorPos({ width - 212, 20 });
            {
                // The panel's size, and a reset of its size and place (grip held moves it).
                Font font(FontRole::Interface, 18);
                std::array<char, 32> label{};
                std::snprintf(label.data(), label.size(), "RESET %.0f%%", s_size.load(std::memory_order_acquire) / panels::kDefaultSize * 100);
                if (style::button(label.data(), { 126, 54 })) {
                    s_resetAsked.store(true, std::memory_order_release);
                }
            }
            ImGui::SameLine(0, 10);
            if (style::button("X##close", { 52, 54 })) {
                s_closeAsked.store(true, std::memory_order_release);
            }
        }

        void drawConsole()
        {
            ConsoleStatus status;
            status.keyboardHeld = s_keyboardHeld.load(std::memory_order_acquire);
            status.windowFocused = s_windowFocused.load(std::memory_order_acquire);
            if (const auto reference = s_selectedReference.load(std::memory_order_acquire)) {
                status.selectedReference = reference;
            }
            s_view.draw(status);
            if (s_view.hasCommands() || s_view.hasReloadRequest()) {
                s_workPending.store(true, std::memory_order_release);
            }
        }

        constexpr ImGuiWindowFlags kWindowFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

        // The panel's one window, filling it. Always paired with endWindow().
        void beginWindow(const char* name, const fw::PanelDrawFrame& frame)
        {
            ImGui::SetNextWindowPos({ 0, 0 }, ImGuiCond_Always);
            ImGui::SetNextWindowSize({ frame.layoutWidth, frame.layoutHeight }, ImGuiCond_Always);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
            ImGui::Begin(name, nullptr, kWindowFlags);
            const auto minimum = ImGui::GetWindowPos();
            ImGui::GetWindowDrawList()->AddRectFilled(minimum, { minimum.x + frame.layoutWidth, minimum.y + frame.layoutHeight }, packed(style::surface()));
        }

        void endWindow()
        {
            ImGui::End();
            ImGui::PopStyleVar();
        }

        void logOnce(std::atomic_bool& logged, const char* what) noexcept
        {
            if (!logged.exchange(true, std::memory_order_relaxed)) {
                logger::error("{} failed", what);
            }
        }

        // ---- RPS UI's callbacks (render thread) -------------------------------------------------

        void setUp(const fw::PanelSetup* setup, float cursorScale) noexcept
        {
            if (!setup || setup->size < sizeof(*setup)) {
                return;
            }
            RPSUI_IMGUI_BIND(setup->imgui);
            style::FrameScope scope(setup->theme, setup->fonts);
            style::applyToContext();
            ImGui::GetStyle().MouseCursorScale = cursorScale;
        }

        void RPSUI_CALL setUpMain(const fw::PanelSetup* setup, void*) noexcept { setUp(setup, 1.0f); }

        // The keyboard panel has more layout units per metre; its cursor stays the main panel's size.
        void RPSUI_CALL setUpKeyboard(const fw::PanelSetup* setup, void*) noexcept { setUp(setup, panels::kKeyboardWidth / panels::kMainWidth); }

        void RPSUI_CALL drawMain(const fw::PanelDrawFrame* frame, void*) noexcept
        {
            if (!frame || frame->size < sizeof(*frame)) {
                return;
            }
            if (frame->backPressed) {
                s_closeAsked.store(true, std::memory_order_release);
            }
            if (std::isfinite(frame->physicalWidth)) {
                s_size.store(std::clamp(frame->physicalWidth, panels::kMinimumSize, panels::kMaximumSize), std::memory_order_release);
            }
            std::unique_lock lock(s_mutex, std::try_to_lock);
            if (!lock.owns_lock() || !isOpen()) {
                return;
            }
            try {
                RPSUI_IMGUI_BIND(frame->imgui);
                style::FrameScope scope(frame->theme, frame->fonts);
                Font font(FontRole::Interface, 26);
                beginWindow("Console##root", *frame);
                drawTopBar();
                constexpr float kBodyTop = 94.0f;
                ImGui::SetCursorPos({ 0.0f, kBodyTop });
                ImGui::BeginChild("body", { frame->layoutWidth, frame->layoutHeight - kBodyTop }, ImGuiChildFlags_None);
                drawConsole();
                ImGui::EndChild();
                style::resizeFrame(frame->hoveredResizeHandle, frame->activeResizeHandle);
                endWindow();
            } catch (...) {
                static std::atomic_bool logged{ false };
                logOnce(logged, "Drawing the panel");
            }
        }

        void RPSUI_CALL drawKeyboard(const fw::PanelDrawFrame* frame, void*) noexcept
        {
            if (!frame || frame->size < sizeof(*frame)) {
                return;
            }
            if (frame->backPressed) {
                s_closeAsked.store(true, std::memory_order_release);
            }
            std::unique_lock lock(s_mutex, std::try_to_lock);
            if (!lock.owns_lock() || !isOpen()) {
                return;
            }
            try {
                RPSUI_IMGUI_BIND(frame->imgui);
                style::FrameScope scope(frame->theme, frame->fonts);
                beginWindow("Keyboard##root", *frame);
                const auto minimum = ImGui::GetWindowPos();
                ImGui::GetWindowDrawList()->AddRect({ minimum.x + 3.0f, minimum.y + 3.0f },
                    { minimum.x + frame->layoutWidth - 3.0f, minimum.y + frame->layoutHeight - 3.0f }, packed(style::accent(0.24f)));
                if (s_keyboard.draw(s_view.line())) {
                    s_view.submit();
                }
                if (s_view.hasCommands()) {
                    s_workPending.store(true, std::memory_order_release);
                }
                endWindow();
            } catch (...) {
                static std::atomic_bool logged{ false };
                logOnce(logged, "Drawing the keyboard");
            }
        }

        // ---- game thread ---------------------------------------------------------------------

        void refreshSelectedReference()
        {
            constexpr std::uint32_t kFrames = 30;
            if (s_selectionAge++ % kFrames == 0) {
                s_selectedReference.store(console::selectedReference().value_or(0), std::memory_order_release);
            }
        }
    }

    panels::Callbacks mainCallbacks() noexcept { return { &setUpMain, &drawMain }; }
    panels::Callbacks keyboardCallbacks() noexcept { return { &setUpKeyboard, &drawKeyboard }; }

    bool open(fw::PanelPose pose)
    {
        if (isOpen()) {
            return true;
        }
        if (const float size = s_size.load(std::memory_order_acquire); size > 0.0f) {
            pose.physicalWidth = size;
        }
        pose.physicalHeight = pose.physicalWidth * panels::kMainHeight / panels::kMainWidth;
        if (!panels::open(pose)) {
            return false;
        }
        s_closeAsked.store(false, std::memory_order_release);
        s_resetAsked.store(false, std::memory_order_release);
        {
            // A command given as the panel closed is not run by a later opening.
            std::scoped_lock lock(s_mutex);
            (void)s_view.takeCommands();
        }
        s_selectionAge = 0;
        s_loadShortcuts = true;  // An edited ConsoleCommands.ini applies on the next opening.
        s_open.store(true, std::memory_order_release);
        return true;
    }

    void close() noexcept
    {
        if (s_open.exchange(false, std::memory_order_acq_rel)) {
            panels::close();
        }
    }

    bool isOpen() noexcept { return s_open.load(std::memory_order_acquire); }

    void closeByPlayer() noexcept
    {
        if (isOpen()) {
            close();
            s_closedByPlayer.store(true, std::memory_order_release);
        }
    }

    bool takeClosedByPlayer() noexcept { return s_closedByPlayer.exchange(false, std::memory_order_acq_rel); }

    void service(std::span<const KeyEvent> keys, bool keyboardHeld, bool windowFocused)
    {
        s_keyboardHeld.store(keyboardHeld, std::memory_order_release);
        s_windowFocused.store(windowFocused, std::memory_order_release);
        if (!isOpen()) {
            return;
        }
        if (s_closeAsked.exchange(false, std::memory_order_acq_rel)) {
            close();
            s_closedByPlayer.store(true, std::memory_order_release);
            return;
        }
        if (s_resetAsked.exchange(false, std::memory_order_acq_rel) && panels::resetLayout()) {
            s_size.store(panels::kDefaultSize, std::memory_order_release);
        }
        panels::syncKeyboard();
        refreshSelectedReference();

        const bool pending = s_workPending.exchange(false, std::memory_order_acq_rel);
        if (keys.empty() && !pending && !s_loadShortcuts) {
            return;
        }
        std::vector<std::string> commands;
        {
            std::scoped_lock lock(s_mutex);
            for (const auto& key : keys) {
                if (key.character) {
                    s_view.onCharacter(key.code);
                } else {
                    s_view.onKey(key.code);
                }
            }
            commands = s_view.takeCommands();
            s_loadShortcuts |= s_view.takeReloadRequest();
        }
        if (std::exchange(s_loadShortcuts, false)) {
            // File I/O outside the mutex, so rendering never waits on the disk.
            auto file = console::loadShortcuts();
            std::scoped_lock lock(s_mutex);
            s_view.setShortcuts(std::move(file.shortcuts), std::move(file.problem));
        }
        // Not under the mutex: the engine prints the echo through the capture hook, and rendering
        // should not wait on it.
        for (const auto& command : commands) {
            console::run(command);
        }
    }
}
