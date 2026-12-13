#pragma once

#include <SKSEMCP/SKSEMenuFramework.hpp>
#include <string>

namespace AutoFocusVR {
    class UI {
    public:
        static void Register();
        static void Unregister();

    private:
        static void __stdcall RenderSettings();
        static void HelpMarker(const char* desc);
    };
} // namespace AutoFocusVR