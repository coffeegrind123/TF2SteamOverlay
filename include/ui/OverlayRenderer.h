/**
 * @file OverlayRenderer.h
 * @brief ImGui overlay rendering system
 * @author TF2 Steam Overlay Team
 * @version 2.0.0
 * @date 2025-01-08
 */

#pragma once

#include <d3d9.h>
#include <windows.h>

namespace TF2Overlay {
    namespace UI {
        /**
         * @brief Overlay renderer class
         */
        class OverlayRenderer {
        public:
            /**
             * @brief Initialize the overlay renderer
             * @param hwnd Game window handle
             * @param device DirectX 9 device
             * @return true if initialization was successful
             */
            static bool Initialize(HWND hwnd, IDirect3DDevice9* device);

            /**
             * @brief Shutdown the overlay renderer
             */
            static void Shutdown();

            /**
             * @brief Render the overlay interface
             */
            static void Render();

            /**
             * @brief Handle device reset
             */
            static void OnDeviceReset();

            /**
             * @brief Handle device lost
             */
            static void OnDeviceLost();

            /**
             * @brief Check if renderer is initialized
             * @return true if initialized
             */
            static bool IsInitialized();

            /**
             * @brief Set overlay visibility
             * @param visible Visibility state
             */
            static void SetVisible(bool visible);

            /**
             * @brief Check if overlay is visible
             * @return true if visible
             */
            static bool IsVisible();

            /**
             * @brief Toggle overlay visibility
             */
            static void ToggleVisibility();

        private:
            /**
             * @brief Render main debug window
             */
            static void RenderMainWindow();

            /**
             * @brief Render HUD overlay
             */
            static void RenderHUD();

            /**
             * @brief Render performance metrics
             */
            static void RenderPerformanceInfo();

            /**
             * @brief Render OBS status
             */
            static void RenderOBSStatus();

            /**
             * @brief Apply overlay theme and styling
             */
            static void ApplyTheme();

        private:
            static bool s_initialized;
            static bool s_visible;
            static HWND s_gameWindow;
            static IDirect3DDevice9* s_device;
        };

        /**
         * @brief Window message handler for ImGui input
         * @param hwnd Window handle
         * @param msg Message type
         * @param wParam WPARAM parameter
         * @param lParam LPARAM parameter
         * @return true if message was handled by ImGui
         */
        bool HandleWindowMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    }
}