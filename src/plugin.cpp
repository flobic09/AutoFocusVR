// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 AutoFocusVR contributors
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#include "Settings.h"
#include "WindowFocusManager.h"
#include "UI.h"
#include "logger.h"
#include <filesystem>
#include <spdlog/spdlog.h>

namespace {
    void EnsureConfigDir() {
        std::filesystem::create_directories("Data/SKSE/Plugins/AutoFocusVR");
    }

    void GenerateDefaultConfig() {
        if (!std::filesystem::exists(AutoFocusVR::Settings::kSettingsPath)) {
            AutoFocusVR::Settings::GetSingleton()->Save(AutoFocusVR::Settings::kSettingsPath);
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
        AutoFocusVR::Settings::GetSingleton()->Load(AutoFocusVR::Settings::kSettingsPath);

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

        // Register UI with SKSE Menu Framework
        AutoFocusVR::UI::Register();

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

    // Load settings early (uses defaults if file doesn't exist yet)
    AutoFocusVR::Settings::GetSingleton()->Load(AutoFocusVR::Settings::kSettingsPath);

    // Apply debug log level from settings
    if (AutoFocusVR::Settings::GetSingleton()->GetConfig().debugLog) {
        spdlog::set_level(spdlog::level::debug);
        spdlog::flush_on(spdlog::level::debug);
    }

    // Register messaging listener
    SKSE::GetMessagingInterface()->RegisterListener(OnMessage);

    return true;
}