#include "PCH.h"

#include "ModsConfig.h"

#include "Host.h"

#include <ModsConfigFO4Api.h>

namespace advanced_console::mods_config
{
    namespace
    {
        using ::mods_config::api::FunctionResult;
        using ::mods_config::api::ModsConfigFO4Client;
        using ::mods_config::api::Params;

        FunctionResult open(const Params&)
        {
            if (const char* refused = host::requestOpen()) {
                return { .done = false, .message = refused };
            }
            ModsConfigFO4Client::get().minimizeMenu();
            return { .done = true, .message = {} };
        }
    }

    void connect() noexcept
    {
        try {
            auto& client = ModsConfigFO4Client::get();
            client.addQuickLaunch("open",
                { .text = "VR Advanced Console", .help = "Run console commands, read the console's output and use your own shortcut buttons.", .buttonText = {} }, &open);
            if (const int error = client.connect("VR_Advanced_Console"); error != 0) {
                logger::error("Mods Config FO4 VR not connected ({}): nothing can open the panel", error);
            } else {
                logger::info("Connected to Mods Config FO4 VR (API {})", client.apiVersion());
            }
        } catch (...) {
            logger::error("Connecting to Mods Config FO4 VR failed");
        }
    }

    void restoreMenu() noexcept
    {
        try {
            ModsConfigFO4Client::get().restoreMenu();
        } catch (...) {
            logger::error("Showing Mods Config FO4 VR's menu again failed");
        }
    }
}
