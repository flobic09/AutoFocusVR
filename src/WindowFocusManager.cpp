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
    m_consecutiveFailures = 0;
    logger::info("WindowFocusManager: Game HWND set to {:#x}", reinterpret_cast<std::uintptr_t>(hwnd));
}

void WindowFocusManager::RunWorker(std::stop_token st) {
    using namespace std::chrono_literals;
    
    while (!st.stop_requested()) {
        std::this_thread::sleep_for(100ms);
        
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
    m_refocusDelayMs = config.refocusDelayMs;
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
        m_lastForegroundTime = std::chrono::steady_clock::now();
        m_consecutiveFailures = 0;
        return;
    }
    
    if (m_wasForeground.exchange(false)) {
        m_lastForegroundTime = std::chrono::steady_clock::now();
        logger::debug("WindowFocusManager: Window lost focus");
    }
    
    // Check skip conditions using cached state
    if (m_gamePaused.load()) {
        m_lastForegroundTime = std::chrono::steady_clock::now(); // Reset timer while paused
        return;
    }
    
    if (m_consoleOpen.load()) {
        m_lastForegroundTime = std::chrono::steady_clock::now();
        return;
    }
    
    if (m_tweenMenuOpen.load()) {
        m_lastForegroundTime = std::chrono::steady_clock::now();
        return;
    }
    
    // Check minimized state
    if (!m_refocusMinimized.load() && IsIconic(wnd)) {
        return;
    }
    
    // Check if enough time has passed
    const auto now = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_lastForegroundTime);
    
    if (elapsed.count() >= m_refocusDelayMs) {
        // Prevent re-entrant refocus attempts
        if (m_refocusInProgress.exchange(true)) {
            return; // Another refocus already in progress
        }
        
        logger::info("WindowFocusManager: Refocusing after {} ms unfocused (failures: {})", elapsed.count(), m_consecutiveFailures.load());
        bool success = RefocusWindow();
        
        if (success) {
            m_lastForegroundTime = now;
            m_consecutiveFailures = 0;
        } else {
            m_consecutiveFailures++;
            // After repeated failures, back off to avoid log spam and CPU waste
            if (m_consecutiveFailures.load() >= 5) {
                // Extend the "last foreground" time to create a longer cooldown
                m_lastForegroundTime = now + std::chrono::seconds(10);
                logger::warn("WindowFocusManager: {} consecutive refocus failures, backing off for 10s", m_consecutiveFailures.load());
            }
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
    
    // First try simple SetForegroundWindow
    if (SetForegroundWindow(wnd)) {
        logger::info("WindowFocusManager: Refocused via SetForegroundWindow");
        return true;
    }
    
    // Log what window currently has foreground (for diagnostics)
    if (foreWnd && foreWnd != wnd) {
        char foreTitle[256] = {0};
        GetWindowTextA(foreWnd, foreTitle, sizeof(foreTitle));
        DWORD forePid = 0;
        GetWindowThreadProcessId(foreWnd, &forePid);
        logger::warn("WindowFocusManager: SetForegroundWindow failed. Foreground window: {:#x} (PID: {}, Title: '{}')", 
                     reinterpret_cast<std::uintptr_t>(foreWnd), forePid, foreTitle);
    }
    
    // Fallback: AttachThreadInput method (like OpenComposite) - NO BringWindowToTop
    DWORD foreThread = GetWindowThreadProcessId(foreWnd, nullptr);
    DWORD thisThread = GetCurrentThreadId();
    
    if (foreThread != thisThread) {
        if (AttachThreadInput(thisThread, foreThread, TRUE)) {
            // Don't call BringWindowToTop - it can hang indefinitely
            SetForegroundWindow(wnd);
            SetFocus(wnd);
            AttachThreadInput(thisThread, foreThread, FALSE);
            
            if (GetForegroundWindow() == wnd) {
                logger::info("WindowFocusManager: Refocused via AttachThreadInput");
                return true;
            }
        }
    }
    
    logger::warn("WindowFocusManager: Refocus failed (both methods)");
    return false;
}

} // namespace AutoFocusVR