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
    m_lastForegroundTime = std::chrono::steady_clock::now();
    m_wasForeground.store(true);
    logger::info("WindowFocusManager: Game HWND set to {:#x}", reinterpret_cast<std::uintptr_t>(hwnd));
}

void WindowFocusManager::RunWorker(std::stop_token st) {
    using namespace std::chrono_literals;
    
    while (!st.stop_requested()) {
        std::this_thread::sleep_for(100ms);
        
        if (st.stop_requested()) break;
        
        // Post the actual check to the game thread via SKSE task interface
        if (auto* taskInterface = SKSE::GetTaskInterface()) {
            taskInterface->AddTask([this]() { RefocusTick(); });
        }
    }
}

void WindowFocusManager::RefocusTick() {
    const auto* settings = Settings::GetSingleton();
    const auto& config = settings->GetConfig();
    
    if (!config.enabled) {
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
    
    const bool isForeground = (GetForegroundWindow() == reinterpret_cast<HWND>(hwnd));
    
    if (isForeground) {
        if (!m_wasForeground.exchange(true)) {
            logger::debug("WindowFocusManager: Window regained focus naturally");
        }
        m_lastForegroundTime = std::chrono::steady_clock::now();
        return;
    }
    
    if (m_wasForeground.exchange(false)) {
        m_lastForegroundTime = std::chrono::steady_clock::now();
        logger::debug("WindowFocusManager: Window lost focus");
    }
    
    // Check skip conditions
    if (config.skipWhenPaused) {
        if (auto* ui = RE::UI::GetSingleton()) {
            if (ui->GameIsPaused()) {
                if (config.debugLog) {
                    logger::debug("WindowFocusManager: Skip refocus - game paused");
                }
                m_lastForegroundTime = std::chrono::steady_clock::now(); // Reset timer while paused
                return;
            }
        }
    }
    
    if (config.skipInConsole) {
        if (auto* ui = RE::UI::GetSingleton()) {
            if (ui->IsMenuOpen(RE::Console::MENU_NAME)) {
                if (config.debugLog) {
                    logger::debug("WindowFocusManager: Skip refocus - console open");
                }
                m_lastForegroundTime = std::chrono::steady_clock::now();
                return;
            }
        }
    }
    
    if (config.skipInTweenMenu) {
        if (auto* ui = RE::UI::GetSingleton()) {
            if (ui->IsMenuOpen(RE::TweenMenu::MENU_NAME)) {
                if (config.debugLog) {
                    logger::debug("WindowFocusManager: Skip refocus - tween menu open");
                }
                m_lastForegroundTime = std::chrono::steady_clock::now();
                return;
            }
        }
    }
    
    // Check minimized state
    if (!config.refocusMinimized && IsIconic(reinterpret_cast<HWND>(hwnd))) {
        if (config.debugLog) {
            logger::debug("WindowFocusManager: Skip refocus - window minimized");
        }
        return;
    }
    
    // Check if enough time has passed
    const auto now = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_lastForegroundTime);
    
    if (elapsed.count() >= config.refocusDelayMs) {
        if (config.debugLog) {
            logger::info("WindowFocusManager: Refocusing after {} ms unfocused", elapsed.count());
        }
        RefocusWindow();
        m_lastForegroundTime = now; // Reset to avoid rapid re-refocus
    }
}

bool WindowFocusManager::RefocusWindow() {
    REX::W32::HWND hwnd = m_gameHwnd.load();
    if (!hwnd || !IsWindow(reinterpret_cast<HWND>(hwnd))) {
        return false;
    }
    
    HWND wnd = reinterpret_cast<HWND>(hwnd);
    
    // First try simple SetForegroundWindow
    if (SetForegroundWindow(wnd)) {
        logger::info("WindowFocusManager: Refocused via SetForegroundWindow");
        return true;
    }
    
    // Fallback: AttachThreadInput method (like OpenComposite)
    DWORD foreThread = GetWindowThreadProcessId(GetForegroundWindow(), nullptr);
    DWORD thisThread = GetCurrentThreadId();
    
    if (foreThread != thisThread) {
        if (AttachThreadInput(thisThread, foreThread, TRUE)) {
            BringWindowToTop(wnd);
            SetForegroundWindow(wnd);
            SetFocus(wnd);
            AttachThreadInput(thisThread, foreThread, FALSE);
            
            if (GetForegroundWindow() == wnd) {
                logger::info("WindowFocusManager: Refocused via AttachThreadInput");
                return true;
            }
        }
    }
    
    logger::warn("WindowFocusManager: Refocus failed");
    return false;
}

} // namespace AutoFocusVR