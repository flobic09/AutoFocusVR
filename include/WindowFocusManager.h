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

#include <thread>
#include <atomic>
#include <chrono>

namespace AutoFocusVR {
    class WindowFocusManager {
    public:
        static WindowFocusManager* GetSingleton();

        bool Start();
        void Stop();
        void SetGameWindowHandle(REX::W32::HWND hwnd);
        REX::W32::HWND GetGameWindowHandle() const { return m_gameHwnd.load(); }

    private:
        WindowFocusManager() = default;
        ~WindowFocusManager() = default;

        void RunWorker(std::stop_token);
        void CheckAndCacheUIState();
        void RefocusIfNeeded();
        bool RefocusWindow();

        std::jthread m_worker;
        std::atomic<bool> m_running{false};
        std::atomic<REX::W32::HWND> m_gameHwnd{nullptr};
        std::atomic<std::chrono::steady_clock::time_point> m_lastForegroundTime{std::chrono::steady_clock::now()};
        std::atomic<bool> m_wasForeground{true};

        // Cached UI state (updated on game thread, read on worker thread)
        std::atomic<bool> m_gamePaused{false};
        std::atomic<bool> m_consoleOpen{false};
        std::atomic<bool> m_tweenMenuOpen{false};
        std::atomic<bool> m_enabled{true};
        std::atomic<int> m_refocusDelayMs{500};
        std::atomic<int> m_checkIntervalMs{3000};
        std::atomic<bool> m_refocusMinimized{false};

        // Prevent re-entrant refocus
        std::atomic<bool> m_refocusInProgress{false};

        // Track consecutive failures for backoff
        std::atomic<int> m_consecutiveFailures{0};

        // Track skip logging state
        std::atomic<bool> m_skipLoggedThisEpisode{false};
    };
} // namespace AutoFocusVR