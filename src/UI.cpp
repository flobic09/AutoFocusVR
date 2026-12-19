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

#include "UI.h"
#include "Settings.h"
#include "WindowFocusManager.h"
#include "logger.h"
#include <algorithm>
#include <Windows.h>

namespace AutoFocusVR {

void UI::HelpMarker(const char* desc) {
    ImGuiMCP::PushStyleColor(ImGuiMCP::ImGuiCol_Text, ImGuiMCP::ImVec4{0.55f, 0.55f, 0.55f, 1.0f});
    ImGuiMCP::TextUnformatted("(?)");
    ImGuiMCP::PopStyleColor();
    if (ImGuiMCP::IsItemHovered()) {
        ImGuiMCP::BeginTooltip();
        ImGuiMCP::PushTextWrapPos(ImGuiMCP::GetFontSize() * 28.0f);
        ImGuiMCP::TextUnformatted(desc);
        ImGuiMCP::PopTextWrapPos();
        ImGuiMCP::EndTooltip();
    }
}

void UI::Register() {
    if (!SKSEMenuFramework::IsInstalled()) {
        logger::warn("SKSE Menu Framework not installed, skipping UI registration");
        return;
    }
    SKSEMenuFramework::SetSection("AutoFocus VR");
    SKSEMenuFramework::AddSectionItem("Settings", RenderSettings);
    logger::info("UI registered with SKSE Menu Framework");
}

void UI::Unregister() {
    // SKSE Menu Framework handles cleanup automatically on plugin unload
}

void __stdcall UI::RenderSettings() {
    auto* settings = Settings::GetSingleton();
    auto& config = settings->GetConfig();
    auto* focusMgr = WindowFocusManager::GetSingleton();

    ImGuiMCP::Text("AutoFocus VR Settings");
    ImGuiMCP::Separator();

    // Status section
    {
        HWND foreWnd = GetForegroundWindow();
        REX::W32::HWND gameHwnd = focusMgr->GetGameWindowHandle();
        bool isForeground = gameHwnd && (foreWnd == reinterpret_cast<HWND>(gameHwnd));

        ImGuiMCP::Text("Status:");
        ImGuiMCP::SameLine();
        if (isForeground) {
            ImGuiMCP::TextColored(ImGuiMCP::ImVec4{0.0f, 1.0f, 0.0f, 1.0f}, "IN FOREGROUND");
        } else {
            ImGuiMCP::TextColored(ImGuiMCP::ImVec4{1.0f, 0.3f, 0.3f, 1.0f}, "NOT IN FOREGROUND");
        }

        ImGuiMCP::SameLine();
        ImGuiMCP::TextDisabled("(Game HWND: %#llx)", reinterpret_cast<unsigned long long>(gameHwnd));

        if (foreWnd && foreWnd != reinterpret_cast<HWND>(gameHwnd)) {
            char foreTitle[256] = {0};
            GetWindowTextA(foreWnd, foreTitle, sizeof(foreTitle));
            ImGuiMCP::Text("Foreground window: %s (%#x)", foreTitle, reinterpret_cast<uintptr_t>(foreWnd));
        }
        ImGuiMCP::Separator();
    }

    bool changed = false;

    // Enabled
    {
        bool enabled = config.enabled;
        if (ImGuiMCP::Checkbox("Enabled", &enabled)) {
            config.enabled = enabled;
            changed = true;
        }
        ImGuiMCP::SameLine();
        HelpMarker("Master toggle for the refocus feature");
    }

    // Refocus delay
    ImGuiMCP::Text("Refocus Delay (ms):");
    ImGuiMCP::SameLine();
    ImGuiMCP::SetNextItemWidth(150);
    {
        int val = config.refocusDelayMs;
        if (ImGuiMCP::SliderInt("##RefocusDelay", &val, 50, 60000, "%d ms")) {
            config.refocusDelayMs = val;
            changed = true;
        }
    }
    ImGuiMCP::SameLine();
    ImGuiMCP::SetNextItemWidth(100);
    {
        int val = config.refocusDelayMs;
        if (ImGuiMCP::InputInt("##RefocusDelayInput", &val, 50, 500, ImGuiMCP::ImGuiInputTextFlags_CharsDecimal)) {
            config.refocusDelayMs = std::clamp(val, 50, 60000);
            changed = true;
        }
    }
    ImGuiMCP::SameLine();
    HelpMarker("Milliseconds the window must be unfocused before refocus triggers (min 50, max 60000)");

    // Check interval
    ImGuiMCP::Text("Check Interval (ms):");
    ImGuiMCP::SameLine();
    ImGuiMCP::SetNextItemWidth(150);
    {
        int val = config.checkIntervalMs;
        if (ImGuiMCP::SliderInt("##CheckInterval", &val, 50, 60000, "%d ms")) {
            config.checkIntervalMs = val;
            changed = true;
        }
    }
    ImGuiMCP::SameLine();
    ImGuiMCP::SetNextItemWidth(100);
    {
        int val = config.checkIntervalMs;
        if (ImGuiMCP::InputInt("##CheckIntervalInput", &val, 50, 500, ImGuiMCP::ImGuiInputTextFlags_CharsDecimal)) {
            config.checkIntervalMs = std::clamp(val, 50, 60000);
            changed = true;
        }
    }
    ImGuiMCP::SameLine();
    HelpMarker("How often to check for focus loss (min 100, max 30000). Lower = faster refocus, higher = more stable. Default 3000ms.");

    ImGuiMCP::Separator();

    // Skip conditions
    {
        bool val = config.skipWhenPaused;
        if (ImGuiMCP::Checkbox("Skip When Paused", &val)) {
            config.skipWhenPaused = val;
            changed = true;
        }
        ImGuiMCP::SameLine();
        HelpMarker("Skip refocus while game is paused (dialogue, containers, books, map, main menu, loading)");
    }

    {
        bool val = config.skipInConsole;
        if (ImGuiMCP::Checkbox("Skip In Console", &val)) {
            config.skipInConsole = val;
            changed = true;
        }
        ImGuiMCP::SameLine();
        HelpMarker("Skip refocus while console is open (redundant with Skip When Paused but explicit)");
    }

    {
        bool val = config.skipInTweenMenu;
        if (ImGuiMCP::Checkbox("Skip In Tween Menu", &val)) {
            config.skipInTweenMenu = val;
            changed = true;
        }
        ImGuiMCP::SameLine();
        HelpMarker("Skip refocus while tween menu (loading/fade) is open (redundant with Skip When Paused but explicit)");
    }

    ImGuiMCP::Separator();

    {
        bool val = config.refocusMinimized;
        if (ImGuiMCP::Checkbox("Refocus Minimized", &val)) {
            config.refocusMinimized = val;
            changed = true;
        }
        ImGuiMCP::SameLine();
        HelpMarker("Attempt to restore and refocus a minimized window");
    }

    {
        bool val = config.debugLog;
        if (ImGuiMCP::Checkbox("Debug Logging", &val)) {
            config.debugLog = val;
            changed = true;
            // Apply immediately to logger
            if (config.debugLog) {
                spdlog::default_logger()->set_level(spdlog::level::debug);
                spdlog::default_logger()->flush_on(spdlog::level::debug);
            } else {
                spdlog::default_logger()->set_level(spdlog::level::info);
            }
        }
        ImGuiMCP::SameLine();
        HelpMarker("Enable verbose debug logging (applies immediately)");
    }

    ImGuiMCP::Separator();

    // Action buttons
    if (ImGuiMCP::Button("Save Settings")) {
        settings->Save(Settings::kSettingsPath);
    }
    ImGuiMCP::SameLine();
    if (ImGuiMCP::Button("Reload Settings")) {
        settings->Load(Settings::kSettingsPath);
    }
    ImGuiMCP::SameLine();
    HelpMarker("Changes apply immediately in-session. Save writes to INI for persistence. Reload re-reads from INI.");

    ImGuiMCP::Spacing();
    ImGuiMCP::TextColored(ImGuiMCP::ImVec4{0.7f, 0.7f, 0.7f, 1.0f}, "Note: Requires SKSE Menu Framework mod installed.");
    ImGuiMCP::TextColored(ImGuiMCP::ImVec4{0.7f, 0.7f, 0.7f, 1.0f}, "Disable/remove 'Skyrim VR Refocused' (Nexus 32737) to avoid conflicts.");
}

} // namespace AutoFocusVR