/**
 * @file Application.h
 * @brief Main application interface for TF2 Steam Overlay
 * @author TF2 Steam Overlay Team
 * @version 2.0.0
 * @date 2025-01-08
 */

#pragma once

#include <windows.h>
#include <d3d9.h>

/**
 * @namespace TF2Overlay
 * @brief Main namespace for all TF2 Steam Overlay functionality
 */
namespace TF2Overlay {
    /**
     * @namespace Core
     * @brief Core application functionality
     */
    namespace Core {
        /**
         * @brief Initialize the TF2 Steam Overlay system
         * @return true if initialization was successful
         */
        bool Initialize();

        /**
         * @brief Shutdown the TF2 Steam Overlay system
         */
        void Shutdown();

        /**
         * @brief Check if the overlay system is initialized
         * @return true if initialized
         */
        bool IsInitialized();
    }

    /**
     * @namespace OBS
     * @brief OBS streaming integration
     */
    namespace OBS {
        /**
         * @brief Initialize OBS bypass system
         */
        void Initialize();

        /**
         * @brief Send clean frame to OBS
         */
        void SendCleanFrame(IDirect3DDevice9* device, const RECT* pSourceRect, 
                           const RECT* pDestRect, HWND hDestWindowOverride, 
                           const RGNDATA* pDirtyRegion);

        /**
         * @brief Check if OBS is detected
         * @return true if OBS is running
         */
        bool IsDetected();

        /**
         * @brief Check if stream-proof is active
         * @return true if stream-proof is working
         */
        bool IsStreamProofActive();
    }

    /**
     * @namespace UI
     * @brief User interface rendering
     */
    namespace UI {
        /**
         * @brief Render the overlay interface
         */
        void RenderInterface();

        /**
         * @brief Check if overlay is visible
         * @return true if overlay is visible
         */
        bool IsVisible();

        /**
         * @brief Set overlay visibility
         * @param visible Visibility state
         */
        void SetVisible(bool visible);
    }
}

// Export functions for DLL interface
extern "C" {
    /**
     * @brief Main initialization function called from DllMain
     */
    void STDMETHODCALLTYPE TF2SteamOverlay_Initialize();

    /**
     * @brief Debug logging function
     * @param format Printf-style format string
     * @param ... Variable arguments
     */
    void DebugLog(const char* format, ...);

    /**
     * @brief Send clean frame to OBS (exported for hooks)
     */
    void SendCleanFrameToOBS(IDirect3DDevice9* device, const RECT* pSourceRect, 
                            const RECT* pDestRect, HWND hDestWindowOverride, 
                            const RGNDATA* pDirtyRegion);
}