/**
 * @file DirectXHooks.cpp
 * @brief DirectX 9 function hooks and window message handling
 * @author TF2 Steam Overlay Hook Team
 * @version 2.0.0
 * @date 2025-01-08
 */

#include "hooks/DirectXHooks.h"
#include "core/Application.h"
#include "core/Config.h"
#include "ui/OverlayRenderer.h"
#include <cstdio>

// External ImGui window procedure handler
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// External functions from renderer.cc
extern void SendCleanFrameToOBS(IDirect3DDevice9* device, const RECT* pSourceRect, 
                               const RECT* pDestRect, HWND hDestWindowOverride, 
                               const RGNDATA* pDirtyRegion);
extern void DebugLog(const char* format, ...);

// Configuration constants
namespace HookConfig {
    constexpr int FRAME_LOG_INTERVAL = 300;  // Log every N frames
    constexpr DWORD OVERLAY_TOGGLE_KEY = VK_F1;  // Key to toggle overlay
}

// Original function pointers (populated during initialization)
decltype(hooks::original_present) hooks::original_present = nullptr;
decltype(hooks::original_reset) hooks::original_reset = nullptr;

// Game window management
namespace GameWindow {
    static HWND g_hwnd = nullptr;
    static WNDPROC g_originalWndProc = nullptr;
    
    /**
     * @brief Callback function to find the game window
     * @param hwnd Window handle to check
     * @param game_pid Game process ID to match against
     * @return FALSE to stop enumeration when target window is found
     */
    BOOL CALLBACK FindWindowCallback(HWND hwnd, LPARAM game_pid) {
        DWORD windowPid = 0;
        GetWindowThreadProcessId(hwnd, &windowPid);

        if (windowPid != static_cast<DWORD>(game_pid)) {
            return TRUE;  // Continue enumeration
        }

        // Found target window
        g_hwnd = hwnd;
        return FALSE;  // Stop enumeration
    }
    
    /**
     * @brief Get the game window handle
     * @return Game window handle, or nullptr if not found
     */
    HWND GetHandle() {
        return g_hwnd;
    }
    
    /**
     * @brief Get the original window procedure
     * @return Original window procedure, or nullptr if not set
     */
    WNDPROC GetOriginalProc() {
        return g_originalWndProc;
    }
    
    /**
     * @brief Set the original window procedure
     * @param wndProc Original window procedure to store
     */
    void SetOriginalProc(WNDPROC wndProc) {
        g_originalWndProc = wndProc;
    }
}

/**
 * @brief Custom window procedure that handles ImGui input and forwards to game
 * @param window Window handle
 * @param message_type Message type
 * @param w_param WPARAM parameter
 * @param l_param LPARAM parameter
 * @return Result of message processing
 */
LRESULT STDMETHODCALLTYPE hooks::user_wndproc(HWND window, UINT message_type, WPARAM w_param, LPARAM l_param) {
    // Let ImGui handle input first (only when overlay is active)
    static bool overlayActive = true;
    if (overlayActive) {
        if (ImGui_ImplWin32_WndProcHandler(window, message_type, w_param, l_param)) {
            return 0;  // ImGui handled the message
        }
    }

    // Forward to original game window procedure
    return CallWindowProc(GameWindow::GetOriginalProc(), window, message_type, w_param, l_param);
}

/**
 * @brief Hooked Present function - renders overlay and manages initialization
 * @param thisptr DirectX 9 device pointer
 * @param src Source rectangle
 * @param dest Destination rectangle
 * @param wnd_override Window handle override
 * @param dirty_region Dirty region data
 * @return Result from original Present function
 */
HRESULT STDMETHODCALLTYPE hooks::user_present(IDirect3DDevice9* thisptr, const RECT* src, const RECT* dest, HWND wnd_override, const RGNDATA* dirty_region) {
    // Initialization state
    static bool initialized = false;
    static bool firstCall = true;
    static bool overlayVisible = true;

    // Log first call for debugging
    if (firstCall) {
        DebugLog("Present hook activated - initializing ImGui system\n");
        firstCall = false;
    }

    // One-time initialization when Present is first called
    if (!initialized && thisptr) {
        DebugLog("Setting up ImGui rendering system...\n");
        
        // Validate D3D device
        HRESULT deviceState = thisptr->TestCooperativeLevel();
        if (deviceState != D3D_OK) {
            DebugLog("D3D device not ready, skipping initialization (state: 0x%08X)\n", deviceState);
            return hooks::original_present(thisptr, src, dest, wnd_override, dirty_region);
        }
        
        // Find the game window
        EnumWindows(GameWindow::FindWindowCallback, GetCurrentProcessId());
        HWND gameWindow = GameWindow::GetHandle();

        if (gameWindow && IsWindow(gameWindow)) {
            DebugLog("Game window found: 0x%p\n", gameWindow);
            
            // Install custom window procedure to handle input
            WNDPROC originalProc = reinterpret_cast<WNDPROC>(
                SetWindowLongPtr(gameWindow, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(hooks::user_wndproc))
            );
            GameWindow::SetOriginalProc(originalProc);

            // Initialize ImGui context and backends
            IMGUI_CHECKVERSION();
            ImGui::CreateContext();
            
            // Configure ImGui settings before backend initialization
            ImGuiIO& io = ImGui::GetIO();
            io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
            io.IniFilename = nullptr;  // Disable .ini file
            
            // Initialize ImGui backends
            if (ImGui_ImplWin32_Init(gameWindow) && ImGui_ImplDX9_Init(thisptr)) {
                DebugLog("ImGui context and backends initialization successful\n");
                initialized = true;
            } else {
                DebugLog("ERROR: ImGui initialization failed\n");
                ImGui::DestroyContext();
            }
        } else {
            DebugLog("WARNING: Could not locate game window for input handling\n");
        }
    }

    // Send clean frame to OBS before rendering overlay (stream-proof)
    SendCleanFrameToOBS(thisptr, src, dest, wnd_override, dirty_region);

    // Handle overlay rendering
    if (initialized) {
        // Check for overlay toggle key
        static bool toggleKeyPressed = false;
        bool toggleKeyDown = (GetAsyncKeyState(HookConfig::OVERLAY_TOGGLE_KEY) & 0x8000) != 0;
        
        if (toggleKeyDown && !toggleKeyPressed) {
            overlayVisible = !overlayVisible;
            DebugLog("Overlay visibility toggled: %s\n", overlayVisible ? "VISIBLE" : "HIDDEN");
        }
        toggleKeyPressed = toggleKeyDown;

        // Render overlay if visible
        if (overlayVisible) {
            try {
                ImGui_ImplDX9_NewFrame();
                ImGui_ImplWin32_NewFrame();
                ImGui::NewFrame();
                
                hooks::draw_interface();
                
                ImGui::EndFrame();
                ImGui::Render();
                ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
            }
            catch (...) {
                DebugLog("Exception in ImGui rendering - disabling overlay\n");
                overlayVisible = false;
            }
        }
    }
    
    // Periodic logging for debugging
    static int frameCounter = 0;
    frameCounter++;
    if (frameCounter % HookConfig::FRAME_LOG_INTERVAL == 0) {
        DebugLog("Present hook active - Frame: %d\n", frameCounter);
    }
    
    // Call original Present function
    return hooks::original_present(thisptr, src, dest, wnd_override, dirty_region);
}

/**
 * @brief Hooked Reset function - handles device reset for ImGui
 * @param thisptr DirectX 9 device pointer
 * @param params Present parameters for device reset
 * @return Result from original Reset function
 */
HRESULT STDMETHODCALLTYPE hooks::user_reset(IDirect3DDevice9* thisptr, D3DPRESENT_PARAMETERS* params) {
    DebugLog("Device Reset requested - invalidating ImGui resources\n");
    
    // Invalidate ImGui device objects before reset
    ImGui_ImplDX9_InvalidateDeviceObjects();
    
    // Call original Reset function
    HRESULT result = hooks::original_reset(thisptr, params);
    
    // Handle reset results
    if (SUCCEEDED(result)) {
        DebugLog("Device Reset successful - recreating ImGui resources\n");
        ImGui_ImplDX9_CreateDeviceObjects();
    } else {
        DebugLog("ERROR: Device Reset failed with HRESULT: 0x%08X\n", result);
    }

    return result;
}