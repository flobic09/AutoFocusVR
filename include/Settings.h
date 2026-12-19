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

#pragma once
// AutoFocus VR settings loaded from AutoFocusVR.ini (SimpleIni)

#include <string>

namespace AutoFocusVR {
    struct Config {
        bool enabled = true;
        int refocusDelayMs = 500;
        int checkIntervalMs = 3000;
        bool skipWhenPaused = true;
        bool skipInConsole = true;
        bool skipInTweenMenu = true;
        bool refocusMinimized = false;
        bool debugLog = false;
    };

    class Settings {
    public:
        static Settings* GetSingleton();
        bool Load(const std::string& path = kSettingsPath);
        void Save(const std::string& path = kSettingsPath) const;
        const Config& GetConfig() const { return m_config; }
        Config& GetConfig() { return m_config; }

        static inline constexpr const char* kSettingsPath = "Data/SKSE/Plugins/AutoFocusVR/AutoFocusVR.ini";

    private:
        Settings() = default;
        Config m_config;
    };
} // namespace AutoFocusVR