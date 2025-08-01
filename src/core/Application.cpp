/**
 * @file Application.cpp
 * @brief Main application implementation for TF2 Steam Overlay
 * @author TF2 Steam Overlay Team
 * @version 2.0.0
 * @date 2025-01-08
 * 
 * Copyright (C) 2017 aixxe <me@aixxe.net>
 * Updated for TF2 and 64-bit support (2025)
 * 
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * 
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 * 
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "core/Application.h"
#include "core/Config.h"
#include "core/Logger.h"
#include "hooks/DirectXHooks.h"
#include "ui/OverlayRenderer.h"
#include "utils/PatternScanner.h"
#include "MinHook.h"

#include <windows.h>
#include <psapi.h>
#include <iostream>
#include <cstdio>
#include <cstdarg>
#include <vector>

using namespace TF2Overlay;

// Global state management
namespace {
    bool g_initialized = false;
    bool g_shutdownRequested = false;
}

/**
 * @brief Debug logging system
 */
namespace DebugLogging {
    static FILE* g_logFile = nullptr;
    
    /**
     * @brief Initialize debug logging system
     */
    void Initialize() {
        if (!g_logFile) {
            fopen_s(&g_logFile, Config::LOG_FILE_PATH, "a");
            if (g_logFile) {
                SYSTEMTIME st;
                GetLocalTime(&st);
                fprintf(g_logFile, "\n=== TF2 Steam Overlay Hook - %04d-%02d-%02d %02d:%02d:%02d ===\n", 
                       st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
            }
        }
    }
    
    /**
     * @brief Cleanup debug logging system
     */
    void Cleanup() {
        if (g_logFile) {
            fflush(g_logFile);
            fclose(g_logFile);
            g_logFile = nullptr;
        }
    }
}

/**
 * @brief Debug logging function with multiple output targets
 * @param format Printf-style format string
 * @param ... Variable arguments
 */
void DebugLog(const char* format, ...) {
    va_list args;
    
    // Initialize logging if not done already
    DebugLogging::Initialize();
    
    // Print to console
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    
    // Print to log file
    if (DebugLogging::g_logFile) {
        va_start(args, format);
        vfprintf(DebugLogging::g_logFile, format, args);
        va_end(args);
        fflush(DebugLogging::g_logFile);
    }
    
    // Output to debug console for development
    va_start(args, format);
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    OutputDebugStringA(buffer);
}

/**
 * @brief OBS streaming bypass system
 */
namespace OBSBypass {
    // State variables
    static bool g_detected = false;
    static bool g_streamProofActive = false;
    static HRESULT (STDMETHODCALLTYPE *g_realPresent)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*) = nullptr;
    
    /**
     * @brief Validate if a pointer points to executable memory outside the given module
     * @param ptr Pointer to validate
     * @param moduleBase Base address of module to exclude
     * @param moduleSize Size of module to exclude
     * @return true if pointer is valid executable memory outside module
     */
    bool IsValidExecutablePointer(uintptr_t ptr, uintptr_t moduleBase, size_t moduleSize) {
        if (!ptr || ptr < 0x10000000) return false;
        
        // Check if pointer is outside the specified module
        if (ptr >= moduleBase && ptr < moduleBase + moduleSize) return false;
        
        // Validate memory protection
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery(reinterpret_cast<void*>(ptr), &mbi, sizeof(mbi))) return false;
        
        return (mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE)) != 0;
    }
    
    /**
     * @brief Find OBS Real Present function using pattern scanning
     * @param obsModule Handle to OBS graphics hook module
     * @return true if Real Present function was found and configured
     */
    bool FindRealPresentFunction(HMODULE obsModule) {
        MODULEINFO moduleInfo;
        if (!GetModuleInformation(GetCurrentProcess(), obsModule, &moduleInfo, sizeof(moduleInfo))) {
            DebugLog("Failed to get OBS module information\n");
            return false;
        }
        
        uintptr_t moduleBase = reinterpret_cast<uintptr_t>(obsModule);
        
        // Try pattern scanning for OBS Real Present function
        uintptr_t realPresentAddr = FindPattern(Config::OBS_HOOK_DLL_NAME, Patterns::OBS_REAL_PRESENT);
        if (realPresentAddr) {
            DebugLog("Found OBS Real Present pattern at: 0x%p\n", reinterpret_cast<void*>(realPresentAddr));
            
            // Extract function pointer from pattern match
            // This would need adjustment based on actual OBS implementation
            uintptr_t* funcPtr = reinterpret_cast<uintptr_t*>(realPresentAddr);
            if (IsValidExecutablePointer(*funcPtr, moduleBase, moduleInfo.SizeOfImage)) {
                g_realPresent = reinterpret_cast<decltype(g_realPresent)>(*funcPtr);
                DebugLog("OBS Real Present function configured: 0x%p\n", g_realPresent);
                return true;
            }
        }
        
        // Fallback: Scan memory for valid function pointers
        DebugLog("Pattern scanning failed, falling back to memory scanning\n");
        uintptr_t moduleEnd = moduleBase + moduleInfo.SizeOfImage;
        
        for (uintptr_t addr = moduleBase; addr < moduleEnd - sizeof(void*); addr += sizeof(void*)) {
            try {
                uintptr_t* potentialPtr = reinterpret_cast<uintptr_t*>(addr);
                if (IsValidExecutablePointer(*potentialPtr, moduleBase, moduleInfo.SizeOfImage)) {
                    g_realPresent = reinterpret_cast<decltype(g_realPresent)>(*potentialPtr);
                    DebugLog("Found potential OBS Real Present via memory scan: 0x%p\n", g_realPresent);
                    return true;
                }
            }
            catch (...) {
                // Continue scanning on access violations
            }
        }
        
        return false;
    }
    
    /**
     * @brief Initialize OBS streaming bypass system
     */
    void Initialize() {
        if (g_detected) return;
        
        DebugLog("Initializing OBS bypass system...\n");
        
        HMODULE obsModule = GetModuleHandleA(Config::OBS_HOOK_DLL_NAME);
        if (!obsModule) {
            DebugLog("OBS graphics hook not detected - stream-proof disabled\n");
            return;
        }
        
        g_detected = true;
        DebugLog("OBS detected at base: 0x%p\n", obsModule);
        
        if (FindRealPresentFunction(obsModule)) {
            g_streamProofActive = true;
            DebugLog("OBS stream-proof system ACTIVE!\n");
        } else {
            DebugLog("Failed to configure OBS stream-proof system\n");
        }
    }
    
    /**
     * @brief Send clean frame to OBS before rendering overlay
     * @param device D3D9 device
     * @param pSourceRect Source rectangle
     * @param pDestRect Destination rectangle  
     * @param hDestWindowOverride Window handle override
     * @param pDirtyRegion Dirty region data
     */
    void SendCleanFrame(IDirect3DDevice9* device, const RECT* pSourceRect, 
                       const RECT* pDestRect, HWND hDestWindowOverride, 
                       const RGNDATA* pDirtyRegion) {
        if (!g_streamProofActive || !g_realPresent) return;
        
        try {
            g_realPresent(device, pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);
            
            static int frameCount = 0;
            frameCount++;
            if (frameCount % Config::LOG_FRAME_INTERVAL == 0) {
                DebugLog("Clean frame #%d sent to OBS\n", frameCount);
            }
        }
        catch (...) {
            DebugLog("Exception in OBS bypass - disabling stream-proof\n");
            g_streamProofActive = false;
        }
    }
    
    // Getters for status information
    bool IsDetected() { return g_detected; }
    bool IsStreamProofActive() { return g_streamProofActive; }
}

// Export OBS functions for use in hooks.cc
void SendCleanFrameToOBS(IDirect3DDevice9* device, const RECT* pSourceRect, 
                         const RECT* pDestRect, HWND hDestWindowOverride, 
                         const RGNDATA* pDirtyRegion) {
    OBSBypass::SendCleanFrame(device, pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);
}

/**
 * @brief Render the overlay interface using ImGui
 * This function is called from the Present hook to draw the overlay
 */
FORCEINLINE void hooks::draw_interface() {
    // Main debug window
    ImGui::SetNextWindowPos(ImVec2(50, 50), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(300, 200), ImGuiCond_FirstUseEver);
    
    if (ImGui::Begin("TF2 Steam Overlay", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Team Fortress 2 Overlay Hook");
        ImGui::Separator();
        
        // Performance information
        ImGui::Text("Frame Rate: %.1f FPS", ImGui::GetIO().Framerate);
        ImGui::Text("Frame Time: %.3f ms", 1000.0f / ImGui::GetIO().Framerate);
        
        ImGui::Separator();
        
        // OBS streaming status
        if (OBSBypass::IsStreamProofActive()) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "✓ OBS Stream-Proof: ACTIVE");
            ImGui::TextWrapped("Streams will show clean gameplay while you see the overlay.");
        } else if (OBSBypass::IsDetected()) {
            ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "⚠ OBS Detected: Stream-Proof INACTIVE");
            ImGui::TextWrapped("OBS is running but stream-proof failed to initialize.");
        } else {
            ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "○ OBS Status: Not Detected");
        }
        
        ImGui::Separator();
        ImGui::TextWrapped("Press F1 to toggle overlay visibility");
    }
    ImGui::End();

    // Minimal HUD overlay in top-left corner
    ImGui::SetNextWindowPos(ImVec2(10, 10));
    ImGui::SetNextWindowBgAlpha(0.3f);
    
    if (ImGui::Begin("HUD", nullptr, 
                     ImGuiWindowFlags_NoTitleBar | 
                     ImGuiWindowFlags_NoResize | 
                     ImGuiWindowFlags_NoMove | 
                     ImGuiWindowFlags_NoScrollbar |
                     ImGuiWindowFlags_AlwaysAutoResize)) {
        
        ImGui::Text("FPS: %.0f", ImGui::GetIO().Framerate);
        
        if (OBSBypass::IsStreamProofActive()) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "STREAM SAFE");
        }
    }
    ImGui::End();
}

/**
 * @brief Steam overlay hook system
 */
namespace SteamOverlay {
    // Forward declaration
    uintptr_t ExtractSteamFunctionFromPattern(uintptr_t patternAddr, const char* patternName);
    /**
     * @brief Find Steam DirectX function using the working pattern
     * @param pattern Pattern to search for
     * @param patternName Name for logging
     * @return Address of Steam DirectX function, or 0 if not found
     */
    uintptr_t FindSteamFunction(const char* pattern, const char* patternName) {
        uintptr_t patternAddr = FindPattern(Config::OVERLAY_DLL_NAME, pattern);
        if (patternAddr) {
            DebugLog("Found %s pattern at: 0x%p\n", patternName, reinterpret_cast<void*>(patternAddr));
            return ExtractSteamFunctionFromPattern(patternAddr, patternName);
        }
        
        DebugLog("Pattern '%s' not found\n", patternName);
        return 0;
    }
    
    /**
     * @brief Extract Steam DirectX function address from a found pattern
     * @param patternAddr Address where pattern was found
     * @param patternName Name for logging
     * @return Address of Steam DirectX function, or 0 if not found
     */
    uintptr_t ExtractSteamFunctionFromPattern(uintptr_t patternAddr, const char* patternName) {
        DebugLog("Extracting Steam function from pattern at: 0x%p\n", reinterpret_cast<void*>(patternAddr));
        
        // The pattern finds the call to FUN_1800899e0, but we need the Steam DirectX function
        // which is passed as the second parameter. Look backwards for the LEA instruction
        // that loads the function address.
        
        // Look for LEA param_2,[FUN_xxxxxxxx] instruction before our pattern
        // Based on analysis, this is exactly 7 bytes before: 48 8D 15 [4-byte relative offset]
        uint8_t* leaAddr = reinterpret_cast<uint8_t*>(patternAddr - 7);
        
        // Verify LEA param_2 instruction: 48 8D 15
        if (leaAddr[0] == 0x48 && leaAddr[1] == 0x8D && leaAddr[2] == 0x15) {
            // Extract relative offset from LEA instruction
            int32_t relativeOffset = *reinterpret_cast<int32_t*>(leaAddr + 3);
            uintptr_t steamFunction = reinterpret_cast<uintptr_t>(leaAddr + 7) + relativeOffset;
            
            DebugLog("Found LEA instruction at offset -7 from pattern\n");
            DebugLog("Extracted %s Steam function: 0x%p (LEA offset: 0x%X)\n", 
                    patternName, reinterpret_cast<void*>(steamFunction), relativeOffset);
            
            return steamFunction;
        }
        
        // Fallback: search in a small range if exact offset doesn't work
        DebugLog("LEA not found at expected offset -7, searching nearby...\n");
        for (int offset = -15; offset <= -3; offset++) {
            uint8_t* searchAddr = reinterpret_cast<uint8_t*>(patternAddr + offset);
            
            if (searchAddr[0] == 0x48 && searchAddr[1] == 0x8D && searchAddr[2] == 0x15) {
                int32_t relativeOffset = *reinterpret_cast<int32_t*>(searchAddr + 3);
                uintptr_t steamFunction = reinterpret_cast<uintptr_t>(searchAddr + 7) + relativeOffset;
                
                DebugLog("Found LEA instruction at offset %d from pattern\n", offset);
                DebugLog("Extracted %s Steam function: 0x%p (LEA offset: 0x%X)\n", 
                        patternName, reinterpret_cast<void*>(steamFunction), relativeOffset);
                
                return steamFunction;
            }
        }
        
        DebugLog("Could not find LEA instruction for %s Steam function\n", patternName);
        return 0;
    }
    
    /**
     * @brief Validate Steam function address
     * @param functionAddr Address of function to validate
     * @param functionName Name of function for logging
     * @return true if function address is valid
     */
    bool ValidateSteamFunction(uintptr_t functionAddr, const char* functionName) {
        if (!functionAddr) {
            DebugLog("Invalid %s function address: null\n", functionName);
            return false;
        }
        
        HMODULE overlayModule = GetModuleHandleA(Config::OVERLAY_DLL_NAME);
        if (!overlayModule) return false;
        
        MODULEINFO moduleInfo;
        if (!GetModuleInformation(GetCurrentProcess(), overlayModule, &moduleInfo, sizeof(moduleInfo))) {
            return false;
        }
        
        uintptr_t moduleBase = reinterpret_cast<uintptr_t>(overlayModule);
        
        // Validate function is within Steam overlay module
        if (functionAddr < moduleBase || functionAddr >= moduleBase + moduleInfo.SizeOfImage) {
            DebugLog("Warning: %s function 0x%p is outside Steam overlay module\n", 
                    functionName, reinterpret_cast<void*>(functionAddr));
        }
        
        // Validate memory is executable
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery(reinterpret_cast<void*>(functionAddr), &mbi, sizeof(mbi))) {
            DebugLog("Failed to query memory for %s function\n", functionName);
            return false;
        }
        
        if (!(mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE))) {
            DebugLog("%s function at 0x%p is not executable (protect: 0x%X)\n", 
                    functionName, reinterpret_cast<void*>(functionAddr), mbi.Protect);
            return false;
        }
        
        DebugLog("Validated %s function: 0x%p\n", functionName, reinterpret_cast<void*>(functionAddr));
        return true;
    }
    
    /**
     * @brief Hook a Steam function using MinHook
     * @param targetFunction Address of function to hook
     * @param hookFunction Pointer to hook function
     * @param originalFunction Pointer to store original function
     * @param functionName Name of function for logging
     * @return true if hook was successful
     */
    bool HookSteamFunction(uintptr_t targetFunction, void* hookFunction, void** originalFunction, const char* functionName) {
        if (!targetFunction || !hookFunction) return false;
        
        // Initialize MinHook if not already done
        static bool minHookInitialized = false;
        if (!minHookInitialized) {
            if (MH_Initialize() != MH_OK) {
                DebugLog("Failed to initialize MinHook\n");
                return false;
            }
            minHookInitialized = true;
            DebugLog("MinHook initialized successfully\n");
        }
        
        // Create hook
        MH_STATUS status = MH_CreateHook(reinterpret_cast<void*>(targetFunction), hookFunction, originalFunction);
        if (status != MH_OK) {
            DebugLog("Failed to create %s hook: %s\n", functionName, MH_StatusToString(status));
            return false;
        }
        
        // Enable hook
        status = MH_EnableHook(reinterpret_cast<void*>(targetFunction));
        if (status != MH_OK) {
            DebugLog("Failed to enable %s hook: %s\n", functionName, MH_StatusToString(status));
            MH_RemoveHook(reinterpret_cast<void*>(targetFunction));
            return false;
        }
        
        DebugLog("%s hook installed successfully (target: 0x%p, hook: 0x%p, original: 0x%p)\n", 
                functionName, reinterpret_cast<void*>(targetFunction), hookFunction, *originalFunction);
        return true;
    }
}

/**
 * @brief Main initialization function for the Steam overlay hook
 * Called from DllMain on a separate thread
 */
void STDMETHODCALLTYPE TF2SteamOverlay_Initialize() {
    DebugLog("=== TF2 Steam Overlay Hook v2.0 - 64-bit Pattern-Based ===\n");
    DebugLog("Build Date: %s %s\n", __DATE__, __TIME__);
    
    // Wait for Steam overlay to fully initialize
    DebugLog("Waiting %dms for Steam overlay initialization...\n", Config::INITIALIZATION_DELAY_MS);
    Sleep(Config::INITIALIZATION_DELAY_MS);
    
    // Initialize OBS bypass system
    OBSBypass::Initialize();
    
    // Verify Steam overlay module is loaded
    HMODULE overlayModule = GetModuleHandleA(Config::OVERLAY_DLL_NAME);
    if (!overlayModule) {
        DebugLog("ERROR: %s not found! Hook requires 64-bit Steam overlay.\n", Config::OVERLAY_DLL_NAME);
        return;
    }
    
    MODULEINFO moduleInfo;
    if (!GetModuleInformation(GetCurrentProcess(), overlayModule, &moduleInfo, sizeof(moduleInfo))) {
        DebugLog("ERROR: Failed to get module information for %s\n", Config::OVERLAY_DLL_NAME);
        return;
    }
    
    DebugLog("Steam overlay module loaded: 0x%p (size: 0x%X)\n", 
             moduleInfo.lpBaseOfDll, moduleInfo.SizeOfImage);
    
    // Extract Steam function addresses using verified working patterns
    DebugLog("Extracting Steam function addresses from call patterns...\n");
    uintptr_t presentFunction = SteamOverlay::FindSteamFunction(Patterns::PRESENT_STORAGE, "Present");
    uintptr_t resetFunction = SteamOverlay::FindSteamFunction(Patterns::RESET_STORAGE, "Reset");
    
    // Validate found functions
    if (!presentFunction || !SteamOverlay::ValidateSteamFunction(presentFunction, "Present")) {
        DebugLog("ERROR: Could not locate valid Present function\n");
        return;
    }
    
    bool resetReady = resetFunction && SteamOverlay::ValidateSteamFunction(resetFunction, "Reset");
    
    DebugLog("Target Present function: 0x%p\n", reinterpret_cast<void*>(presentFunction));
    if (resetReady) {
        DebugLog("Target Reset function: 0x%p\n", reinterpret_cast<void*>(resetFunction));
    }
    
    // Install hooks using MinHook
    if (!SteamOverlay::HookSteamFunction(presentFunction, &hooks::user_present, 
                                        reinterpret_cast<void**>(&hooks::original_present), "Present")) {
        DebugLog("ERROR: Failed to install Present hook\n");
        return;
    }
    
    if (resetReady) {
        if (!SteamOverlay::HookSteamFunction(resetFunction, &hooks::user_reset, 
                                           reinterpret_cast<void**>(&hooks::original_reset), "Reset")) {
            DebugLog("WARNING: Failed to install Reset hook (non-critical)\n");
        }
    }
    
    DebugLog("Hooked Present: 0x%p -> 0x%p (original: 0x%p)\n", 
            reinterpret_cast<void*>(presentFunction), &hooks::user_present, hooks::original_present);
    if (resetReady) {
        DebugLog("Hooked Reset: 0x%p -> 0x%p (original: 0x%p)\n", 
                reinterpret_cast<void*>(resetFunction), &hooks::user_reset, hooks::original_reset);
    }
    
    DebugLog("=== TF2 Steam Overlay Hook Initialization Complete ===\n");
}

/**
 * @brief DLL entry point
 * @param dll_instance Handle to DLL module
 * @param call_reason Reason for calling function
 * @param reserved Reserved parameter
 * @return TRUE if successful, FALSE otherwise
 */
BOOL WINAPI DllMain(HINSTANCE dll_instance, DWORD call_reason, LPVOID reserved) {
    UNREFERENCED_PARAMETER(reserved);
    DisableThreadLibraryCalls(dll_instance);

    switch (call_reason) {
    case DLL_PROCESS_ATTACH:
        DebugLog("=== TF2 Steam Overlay Hook DLL Loaded ===\n");
        DebugLog("Process: %s (PID: %d)\n", "TF2", GetCurrentProcessId());
        
        // Start initialization on separate thread to avoid blocking DLL load
        CreateThread(nullptr, 0, 
                    reinterpret_cast<LPTHREAD_START_ROUTINE>(TF2SteamOverlay_Initialize), 
                    nullptr, 0, nullptr);
        break;
        
    case DLL_PROCESS_DETACH:
        DebugLog("=== TF2 Steam Overlay Hook DLL Unloading ===\n");
        DebugLogging::Cleanup();
        break;
    }

    return TRUE;
}

/**
 * @brief Implementation of TF2Overlay::OBS namespace functions
 */
namespace TF2Overlay {
    namespace OBS {
        void Initialize() {
            OBSBypass::Initialize();
        }

        void SendCleanFrame(IDirect3DDevice9* device, const RECT* pSourceRect, 
                           const RECT* pDestRect, HWND hDestWindowOverride, 
                           const RGNDATA* pDirtyRegion) {
            // Implementation handled by external SendCleanFrameToOBS function
            SendCleanFrameToOBS(device, pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);
        }

        bool IsDetected() {
            return OBSBypass::IsDetected();
        }

        bool IsStreamProofActive() {
            return OBSBypass::IsStreamProofActive();
        }
    }
}