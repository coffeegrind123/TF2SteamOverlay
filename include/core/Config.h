/**
 * @file Config.h
 * @brief Configuration constants and settings for TF2 Steam Overlay
 * @author TF2 Steam Overlay Team
 * @version 2.0.0
 * @date 2025-01-08
 */

#pragma once

#include <windows.h>

namespace TF2Overlay {
    namespace Config {
        // Version information
        constexpr const char* VERSION = "2.0.0";
        constexpr const char* BUILD_DATE = __DATE__ " " __TIME__;
        constexpr const char* PROJECT_NAME = "TF2 Steam Overlay";

        // Module names
        constexpr const char* STEAM_OVERLAY_DLL = "gameoverlayrenderer64.dll";
        constexpr const char* OBS_HOOK_DLL = "graphics-hook64.dll";
        constexpr const char* OBS_HOOK_DLL_NAME = "graphics-hook64.dll";
        constexpr const char* OVERLAY_DLL_NAME = "gameoverlayrenderer64.dll";

        // File paths
        constexpr const char* LOG_FILE_PATH = "C:\\temp\\tf2_steam_overlay.log";
        constexpr const char* CONFIG_FILE_PATH = "tf2_overlay_config.ini";

        // Timing configuration
        constexpr DWORD INITIALIZATION_DELAY_MS = 3000;
        constexpr DWORD RETRY_DELAY_MS = 500;
        constexpr int MAX_RETRY_ATTEMPTS = 10;
        constexpr int FRAME_LOG_INTERVAL = 300;
        constexpr int LOG_FRAME_INTERVAL = 300;

        // Input configuration
        constexpr DWORD OVERLAY_TOGGLE_KEY = VK_F1;
        constexpr DWORD MENU_TOGGLE_KEY = VK_INSERT;

        // UI configuration
        constexpr float DEFAULT_WINDOW_ALPHA = 0.9f;
        constexpr bool SHOW_FPS_COUNTER = true;
        constexpr bool SHOW_STREAM_STATUS = true;

        // OBS integration
        constexpr bool ENABLE_OBS_BYPASS = true;
        constexpr int OBS_SCAN_TIMEOUT_MS = 5000;
    }

    /**
     * @brief Pattern signatures for Steam overlay function locations
     */
    namespace Patterns {
        // Updated Steam overlay patterns for new hooking architecture (2025)
        // These are the working patterns verified on current Steam builds
        constexpr const char* PRESENT_STORAGE = "48 8B ? 88 00 00 00 E8";
        constexpr const char* RESET_STORAGE = "48 8B ? 80 00 00 00 E8";
        
        // Direct function patterns for new approach (based on Ghidra analysis)
        // These patterns are more specific to avoid false matches
        
        // Alternative approach: Look for the actual function addresses via exports or symbols
        // Since direct pattern matching of function bodies is unreliable, we'll focus on
        // the call patterns that reference these functions with their specific offsets
        constexpr const char* STEAM_PRESENT_FUNCTION = nullptr; // Will use call pattern extraction
        constexpr const char* STEAM_RESET_FUNCTION = nullptr;   // Will use call pattern extraction
        
        // Hook registration function pattern
        constexpr const char* HOOK_REGISTRATION_FUNCTION = "48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC ? 48 8B FA 48 8B F1";
        
        // OBS patterns
        constexpr const char* OBS_REAL_PRESENT = "48 89 5C 24 ? 57 48 83 EC ? 48 8B DA";
        
        // Steam overlay hook installation patterns
        constexpr const char* HOOK_INSTALL_POINT = "48 89 ? ? ? ? ? 48 8B ? ? ? ? ? 48 89 ? ? ? ? ? 48 8B ? FF ? ? ? ? ?";
        constexpr const char* HOOK_VERIFY_PATTERN = "48 8B 05 ? ? ? ? FF D0";
    }

    /**
     * @brief Build configuration
     */
    namespace BuildConfig {
#ifdef _DEBUG
        constexpr bool DEBUG_BUILD = true;
        constexpr bool ENABLE_CONSOLE_LOGGING = true;
        constexpr bool ENABLE_FILE_LOGGING = true;
        constexpr bool VERBOSE_LOGGING = true;
#else
        constexpr bool DEBUG_BUILD = false;
        constexpr bool ENABLE_CONSOLE_LOGGING = false;
        constexpr bool ENABLE_FILE_LOGGING = true;
        constexpr bool VERBOSE_LOGGING = false;
#endif

        // Target architecture
#ifdef _WIN64
        constexpr bool IS_64BIT = true;
        constexpr const char* ARCHITECTURE = "x64";
#else
        static_assert(false, "32-bit builds are not supported");
#endif
    }
}