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