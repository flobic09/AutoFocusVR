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
        
    private:
        WindowFocusManager() = default;
        ~WindowFocusManager() = default;
        
        void RunWorker(std::stop_token);
        void RefocusTick();
        bool ShouldRefocus() const;
        bool RefocusWindow();
        
        std::jthread m_worker;
        std::atomic<bool> m_running{false};
        std::atomic<REX::W32::HWND> m_gameHwnd{nullptr};
        std::chrono::steady_clock::time_point m_lastForegroundTime;
        std::atomic<bool> m_wasForeground{true};
    };
}