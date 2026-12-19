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

#include "WindowFocusManager.h"
#include "Settings.h"
#include "logger.h"
#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <Windows.h>

namespace AutoFocusVR {

WindowFocusManager* WindowFocusManager::GetSingleton() {
    static WindowFocusManager instance;
    return &instance;
}

bool WindowFocusManager::Start() {
    if (m_running.exchange(true)) {
        return true;
    }

    m_worker = std::jthread([this](std::stop_token st) { RunWorker(st); });
    logger::info("WindowFocusManager: Worker started");
    return true;
}

void WindowFocusManager::Stop() {
    if (!m_running.exchange(false)) {
        return;
    }

    if (m_worker.joinable()) {
        m_worker.request_stop();
        m_worker.join();
    }
    logger::info("WindowFocusManager: Worker stopped");
}

void WindowFocusManager::SetGameWindowHandle(REX::W32::HWND hwnd) {
    m_gameHwnd.store(hwnd);
    m_lastForegroundTime.store(std::chrono::steady_clock::now());
    m_wasForeground.store(true);
    m_consecutiveFailures = 0;
    logger::info("WindowFocusManager: Game HWND set to {:#x}", reinterpret_cast<std::uintptr_t>(hwnd));
}

void WindowFocusManager::RunWorker(std::stop_token st) {
    using namespace std::chrono_literals;

    while (!st.stop_requested()) {
        // Sleep in small slices to respond quickly to stop requests and config changes
        constexpr auto slice = 50ms;
        const int intervalMs = m_checkIntervalMs.load();
        const auto totalSlices = (intervalMs + slice.count() - 1) / slice.count();

        for (int i = 0; i < totalSlices && !st.stop_requested(); ++i) {
            std::this_thread::sleep_for(slice);
        }

        if (st.stop_requested()) break;

        // Check and cache UI state on game thread
        if (auto* taskInterface = SKSE::GetTaskInterface()) {
            taskInterface->AddTask([this]() { CheckAndCacheUIState(); });
        }

        // Do the refocus check on worker thread (not blocking SKSE task queue)
        RefocusIfNeeded();
    }
}

void WindowFocusManager::CheckAndCacheUIState() {
    const auto* settings = Settings::GetSingleton();
    const auto& config = settings->GetConfig();

    m_enabled.store(config.enabled);
    m_refocusDelayMs.store(config.refocusDelayMs);
    m_checkIntervalMs.store(config.checkIntervalMs);
    m_refocusMinimized.store(config.refocusMinimized);

    if (auto* ui = RE::UI::GetSingleton()) {
        m_gamePaused.store(ui->GameIsPaused());
        m_consoleOpen.store(ui->IsMenuOpen(RE::Console::MENU_NAME));
        m_tweenMenuOpen.store(ui->IsMenuOpen(RE::TweenMenu::MENU_NAME));
    }
}

void WindowFocusManager::RefocusIfNeeded() {
    if (!m_enabled.load()) {
        return;
    }

    REX::W32::HWND hwnd = m_gameHwnd.load();
    if (!hwnd || !IsWindow(reinterpret_cast<HWND>(hwnd))) {
        // Try to re-resolve from Main
        if (auto* main = RE::Main::GetSingleton()) {
            hwnd = main->GetMainRuntimeData().wnd;
            if (hwnd && IsWindow(reinterpret_cast<HWND>(hwnd))) {
                m_gameHwnd.store(hwnd);
            } else {
                return;
            }
        } else {
            return;
        }
    }

    HWND wnd = reinterpret_cast<HWND>(hwnd);
    const bool isForeground = (GetForegroundWindow() == wnd);

    if (isForeground) {
        if (!m_wasForeground.exchange(true)) {
            logger::debug("WindowFocusManager: Window regained focus naturally");
        }
        m_lastForegroundTime.store(std::chrono::steady_clock::now());
        m_consecutiveFailures = 0;
        m_skipLoggedThisEpisode.store(false);
        return;
    }

    if (m_wasForeground.exchange(false)) {
        m_lastForegroundTime.store(std::chrono::steady_clock::now());
        logger::debug("WindowFocusManager: Window lost focus");
        m_skipLoggedThisEpisode.store(false);
    }

    // Check skip conditions using cached state, log once per episode
    if (m_gamePaused.load()) {
        m_lastForegroundTime.store(std::chrono::steady_clock::now()); // Reset timer while paused
        if (!m_skipLoggedThisEpisode.exchange(true)) {
            logger::info("Refocus skipped: game paused");
        } else if (Settings::GetSingleton()->GetConfig().debugLog) {
            logger::debug("Refocus skipped: game paused");
        }
        return;
    }

    if (m_consoleOpen.load()) {
        m_lastForegroundTime.store(std::chrono::steady_clock::now());
        if (!m_skipLoggedThisEpisode.exchange(true)) {
            logger::info("Refocus skipped: console open");
        } else if (Settings::GetSingleton()->GetConfig().debugLog) {
            logger::debug("Refocus skipped: console open");
        }
        return;
    }

    if (m_tweenMenuOpen.load()) {
        m_lastForegroundTime.store(std::chrono::steady_clock::now());
        if (!m_skipLoggedThisEpisode.exchange(true)) {
            logger::info("Refocus skipped: tween menu open");
        } else if (Settings::GetSingleton()->GetConfig().debugLog) {
            logger::debug("Refocus skipped: tween menu open");
        }
        return;
    }

    // Check minimized state
    if (!m_refocusMinimized.load() && IsIconic(wnd)) {
        if (!m_skipLoggedThisEpisode.exchange(true)) {
            logger::info("Refocus skipped: window minimized");
        } else if (Settings::GetSingleton()->GetConfig().debugLog) {
            logger::debug("Refocus skipped: window minimized");
        }
        return;
    }

    // Clear skip log flag since we're now eligible for refocus
    m_skipLoggedThisEpisode.store(false);

    // Check if enough time has passed
    const auto now = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_lastForegroundTime.load());

    if (elapsed.count() >= m_refocusDelayMs.load()) {
        // Prevent re-entrant refocus attempts
        if (m_refocusInProgress.exchange(true)) {
            return; // Another refocus already in progress
        }

        logger::info("WindowFocusManager: Refocusing after {} ms unfocused (failures: {})", elapsed.count(), m_consecutiveFailures.load());
        bool success = RefocusWindow();

        if (success) {
            m_lastForegroundTime.store(now);
            m_consecutiveFailures = 0;
        } else {
            int failures = ++m_consecutiveFailures;
            // Exponential backoff starting from first failure: 2x, 4x, 8x... capped at 30s
            int intervalMs = m_checkIntervalMs.load();
            int multiplier = 1;
            for (int i = 1; i < failures; ++i) {
                multiplier *= 2;
                if (multiplier > 8) { multiplier = 8; break; }
            }
            int backoffMs = intervalMs * multiplier;
            if (backoffMs > 30000) backoffMs = 30000;
            m_lastForegroundTime.store(now + std::chrono::milliseconds(backoffMs));
            logger::warn("WindowFocusManager: Refocus failed ({}), backing off for {} ms", failures, backoffMs);
        }

        m_refocusInProgress.store(false);
    }
}

bool WindowFocusManager::RefocusWindow() {
    REX::W32::HWND hwnd = m_gameHwnd.load();
    if (!hwnd || !IsWindow(reinterpret_cast<HWND>(hwnd))) {
        return false;
    }

    HWND wnd = reinterpret_cast<HWND>(hwnd);
    HWND foreWnd = GetForegroundWindow();

    // Try to allow foreground activation (helps with Vista+ restrictions)
    AllowSetForegroundWindow(ASFW_ANY);

    // Step 1: Try simple SetForegroundWindow
    if (SetForegroundWindow(wnd)) {
        logger::info("WindowFocusManager: Refocused via SetForegroundWindow");
        return true;
    }

    DWORD lastErr = GetLastError();
    logger::warn("WindowFocusManager: SetForegroundWindow failed (err={}). Foreground: {:#x}", lastErr, reinterpret_cast<std::uintptr_t>(foreWnd));

    // Step 2: SwitchToThisWindow (documented Win32 focus switch)
    SwitchToThisWindow(wnd, TRUE);
    if (GetForegroundWindow() == wnd) {
        logger::info("WindowFocusManager: Refocused via SwitchToThisWindow");
        return true;
    }

    lastErr = GetLastError();
    logger::warn("WindowFocusManager: SwitchToThisWindow failed (err={})", lastErr);

    // Step 3: Simulated ALT tap + SetForegroundWindow (satisfies "last input" rule)
    // This mimics the user pressing ALT to unlock foreground
    keybd_event(VK_MENU, 0, 0, 0);
    keybd_event(VK_MENU, 0, KEYEVENTF_KEYUP, 0);
    if (SetForegroundWindow(wnd)) {
        logger::info("WindowFocusManager: Refocused via ALT+SetForegroundWindow");
        return true;
    }

    lastErr = GetLastError();
    logger::warn("WindowFocusManager: ALT+SetForegroundWindow failed (err={})", lastErr);

    // Log what window currently has foreground (for diagnostics)
    if (foreWnd && foreWnd != wnd) {
        char foreTitle[256] = {0};
        GetWindowTextA(foreWnd, foreTitle, sizeof(foreTitle));
        DWORD forePid = 0;
        GetWindowThreadProcessId(foreWnd, &forePid);
        logger::warn("WindowFocusManager: All refocus methods failed. Foreground window: {:#x} (PID: {}, Title: '{}')",
                     reinterpret_cast<std::uintptr_t>(foreWnd), forePid, foreTitle);
    }

    return false;
}

} // namespace AutoFocusVR