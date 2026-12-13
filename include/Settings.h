#pragma once
// AutoFocus VR settings loaded from AutoFocusVR.ini (SimpleIni)

#include <string>

namespace AutoFocusVR {
    struct Config {
        bool enabled = true;
        int refocusDelayMs = 500;
        bool skipWhenPaused = true;
        bool skipInConsole = true;
        bool skipInTweenMenu = true;
        bool refocusMinimized = false;
        bool debugLog = false;
    };

    class Settings {
    public:
        static Settings* GetSingleton();
        bool Load(const std::string& path);
        void Save(const std::string& path) const;
        const Config& GetConfig() const { return m_config; }

    private:
        Settings() = default;
        Config m_config;
    };
}