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