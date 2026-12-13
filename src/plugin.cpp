#include "Settings.h"
#include "WindowFocusManager.h"
#include "logger.h"
#include <filesystem>
#include <Windows.h>

namespace {
    std::string g_settingsPath = "Data/SKSE/Plugins/AutoFocusVR/AutoFocusVR.ini";

    void EnsureConfigDir() {
        std::filesystem::create_directories("Data/SKSE/Plugins/AutoFocusVR");
    }

    void GenerateDefaultConfig() {
        if (!std::filesystem::exists(g_settingsPath)) {
            AutoFocusVR::Settings::GetSingleton()->Save(g_settingsPath);
        }
    }
}

void OnMessage(SKSE::MessagingInterface::Message* message) {
    if (message->type == SKSE::MessagingInterface::kDataLoaded) {
        logger::info("Data loaded, initializing AutoFocus VR...");

        // Ensure config directory exists
        EnsureConfigDir();

        // Generate default config if missing
        GenerateDefaultConfig();

        // Load settings
        AutoFocusVR::Settings::GetSingleton()->Load(g_settingsPath);

        // Get game window handle from Main
        if (auto* main = RE::Main::GetSingleton()) {
            auto hwnd = main->GetMainRuntimeData().wnd;
            if (hwnd && IsWindow(reinterpret_cast<HWND>(hwnd))) {
                AutoFocusVR::WindowFocusManager::GetSingleton()->SetGameWindowHandle(hwnd);
            } else {
                logger::warn("WindowFocusManager: Could not get valid game HWND from Main");
            }
        }

        // Start the focus manager
        AutoFocusVR::WindowFocusManager::GetSingleton()->Start();

        logger::info("AutoFocus VR initialized");
    }
    else if (message->type == SKSE::MessagingInterface::kPostLoadGame) {
        // Re-resolve window handle on load (in case it changed)
        if (auto* main = RE::Main::GetSingleton()) {
            auto hwnd = main->GetMainRuntimeData().wnd;
            if (hwnd && IsWindow(reinterpret_cast<HWND>(hwnd))) {
                AutoFocusVR::WindowFocusManager::GetSingleton()->SetGameWindowHandle(hwnd);
            }
        }
        logger::info("Post load game - window handle refreshed");
    }
    else if (message->type == SKSE::MessagingInterface::kNewGame) {
        // Re-resolve window handle on new game
        if (auto* main = RE::Main::GetSingleton()) {
            auto hwnd = main->GetMainRuntimeData().wnd;
            if (hwnd && IsWindow(reinterpret_cast<HWND>(hwnd))) {
                AutoFocusVR::WindowFocusManager::GetSingleton()->SetGameWindowHandle(hwnd);
            }
        }
        logger::info("New game started - window handle refreshed");
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* skse) {
    SetupLog();
    logger::info("AutoFocus VR loaded");

    // VR-only guard
    if (!REL::Module::IsVR()) {
        logger::error("AutoFocus VR: This plugin is for Skyrim VR only. Aborting load.");
        return false;
    }

    SKSE::Init(skse);

    // Ensure config directory and default config
    EnsureConfigDir();
    GenerateDefaultConfig();

    // Load settings early for any pre-data-loaded use
    AutoFocusVR::Settings::GetSingleton()->Load(g_settingsPath);

    // Register messaging listener
    SKSE::GetMessagingInterface()->RegisterListener(OnMessage);

    return true;
}