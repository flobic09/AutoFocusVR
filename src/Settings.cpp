#include "Settings.h"
#include <SimpleIni.h>
#include "logger.h"
#include <algorithm>
#include <filesystem>

namespace AutoFocusVR {

Settings* Settings::GetSingleton() {
    static Settings instance;
    return &instance;
}

bool Settings::Load(const std::string& path) {
    CSimpleIniA ini;
    SI_Error err = ini.LoadFile(path.c_str());
    if (err < 0) {
        logger::warn("Settings::Load: Failed to load {} (error={}), using defaults", path, err);
        return false;
    }
    logger::info("Settings::Load: Successfully loaded {}", path);

    // RefocusDelayMs: clamp to [50, 60000], warn if clamped
    {
        int raw = static_cast<int>(ini.GetLongValue("General", "RefocusDelayMs", 500));
        int clamped = std::clamp(raw, 50, 60000);
        if (raw != clamped) {
            logger::warn("Settings::Load: RefocusDelayMs={} clamped to {}", raw, clamped);
        }
        m_config.refocusDelayMs = clamped;
    }

    // CheckIntervalMs: clamp to [100, 30000], warn if clamped
    {
        int raw = static_cast<int>(ini.GetLongValue("General", "CheckIntervalMs", 3000));
        int clamped = std::clamp(raw, 100, 30000);
        if (raw != clamped) {
            logger::warn("Settings::Load: CheckIntervalMs={} clamped to {}", raw, clamped);
        }
        m_config.checkIntervalMs = clamped;
    }

    m_config.skipWhenPaused = ini.GetBoolValue("General", "SkipWhenPaused", true);
    m_config.skipInConsole = ini.GetBoolValue("General", "SkipInConsole", true);
    m_config.skipInTweenMenu = ini.GetBoolValue("General", "SkipInTweenMenu", true);
    m_config.refocusMinimized = ini.GetBoolValue("General", "RefocusMinimized", false);
    m_config.debugLog = ini.GetBoolValue("General", "DebugLog", false);

    logger::info("Settings::Load: Enabled={} RefocusDelayMs={} CheckIntervalMs={} SkipWhenPaused={} SkipInConsole={} SkipInTweenMenu={} RefocusMinimized={} DebugLog={}",
                 m_config.enabled, m_config.refocusDelayMs, m_config.checkIntervalMs, m_config.skipWhenPaused,
                 m_config.skipInConsole, m_config.skipInTweenMenu, m_config.refocusMinimized, m_config.debugLog);

    return true;
}

void Settings::Save(const std::string& path) const {
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());

    CSimpleIniA ini;
    ini.SetBoolValue("General", "Enabled", m_config.enabled);
    ini.SetLongValue("General", "RefocusDelayMs", m_config.refocusDelayMs);
    ini.SetLongValue("General", "CheckIntervalMs", m_config.checkIntervalMs);
    ini.SetBoolValue("General", "SkipWhenPaused", m_config.skipWhenPaused);
    ini.SetBoolValue("General", "SkipInConsole", m_config.skipInConsole);
    ini.SetBoolValue("General", "SkipInTweenMenu", m_config.skipInTweenMenu);
    ini.SetBoolValue("General", "RefocusMinimized", m_config.refocusMinimized);
    ini.SetBoolValue("General", "DebugLog", m_config.debugLog);

    if (!ini.SaveFile(path.c_str())) {
        logger::error("Settings::Save: Could not save settings to {}", path);
    } else {
        logger::info("Settings::Save: Saved settings to {}", path);
        logger::info("Settings::Save: Enabled={} RefocusDelayMs={} CheckIntervalMs={} SkipWhenPaused={} SkipInConsole={} SkipInTweenMenu={} RefocusMinimized={} DebugLog={}",
                     m_config.enabled, m_config.refocusDelayMs, m_config.checkIntervalMs, m_config.skipWhenPaused,
                     m_config.skipInConsole, m_config.skipInTweenMenu, m_config.refocusMinimized, m_config.debugLog);
    }
}

} // namespace AutoFocusVR