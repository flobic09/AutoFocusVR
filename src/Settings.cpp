#include "Settings.h"
#include <SimpleIni.h>
#include "logger.h"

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

        m_config.enabled = ini.GetBoolValue("General", "Enabled", true);
        m_config.refocusDelayMs = std::max(50, static_cast<int>(ini.GetLongValue("General", "RefocusDelayMs", 500)));
        m_config.skipWhenPaused = ini.GetBoolValue("General", "SkipWhenPaused", true);
        m_config.skipInConsole = ini.GetBoolValue("General", "SkipInConsole", true);
        m_config.skipInTweenMenu = ini.GetBoolValue("General", "SkipInTweenMenu", true);
        m_config.refocusMinimized = ini.GetBoolValue("General", "RefocusMinimized", false);
        m_config.debugLog = ini.GetBoolValue("General", "DebugLog", false);

        logger::info("Settings::Load: Enabled={} RefocusDelayMs={} SkipWhenPaused={} SkipInConsole={} SkipInTweenMenu={} RefocusMinimized={} DebugLog={}",
                     m_config.enabled, m_config.refocusDelayMs, m_config.skipWhenPaused,
                     m_config.skipInConsole, m_config.skipInTweenMenu, m_config.refocusMinimized, m_config.debugLog);

        return true;
    }

    void Settings::Save(const std::string& path) const {
        CSimpleIniA ini;
        ini.SetBoolValue("General", "Enabled", m_config.enabled);
        ini.SetLongValue("General", "RefocusDelayMs", m_config.refocusDelayMs);
        ini.SetBoolValue("General", "SkipWhenPaused", m_config.skipWhenPaused);
        ini.SetBoolValue("General", "SkipInConsole", m_config.skipInConsole);
        ini.SetBoolValue("General", "SkipInTweenMenu", m_config.skipInTweenMenu);
        ini.SetBoolValue("General", "RefocusMinimized", m_config.refocusMinimized);
        ini.SetBoolValue("General", "DebugLog", m_config.debugLog);

        if (!ini.SaveFile(path.c_str())) {
            logger::error("Settings::Save: Could not save settings to {}", path);
        } else {
            logger::info("Settings::Save: Saved settings to {}", path);
        }
    }
}