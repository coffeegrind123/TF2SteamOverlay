/**
 * @file DirectXHooks.h
 * @brief DirectX 9 function hooks and overlay interface declarations
 * @author TF2 Steam Overlay Hook Team
 * @version 2.0.0
 * @date 2025-01-08
 */

#pragma once

#include <d3d9.h>
#include <imgui.h>
#include <imgui_impl_dx9.h>
#include <imgui_impl_win32.h>

/**
 * @brief Hook management namespace
 * Contains all DirectX 9 function hooks and overlay rendering functionality
 */
namespace hooks {
    // Function pointer types for DirectX 9 functions
    using PresentFunction = HRESULT(STDMETHODCALLTYPE*)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);
    using ResetFunction = HRESULT(STDMETHODCALLTYPE*)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
    using WndProcFunction = LRESULT(STDMETHODCALLTYPE*)(HWND, UINT, WPARAM, LPARAM);

    /**
     * @brief Pointers to original DirectX 9 functions
     * These are populated during initialization and called from our hooks
     */
    extern PresentFunction original_present;
    extern ResetFunction original_reset;

    /**
     * @brief Hooked DirectX 9 Present function
     * Renders the overlay and handles initialization
     * @param device DirectX 9 device pointer
     * @param pSourceRect Source rectangle
     * @param pDestRect Destination rectangle  
     * @param hDestWindowOverride Window handle override
     * @param pDirtyRegion Dirty region data
     * @return Result from original Present function
     */
    extern HRESULT STDMETHODCALLTYPE user_present(IDirect3DDevice9* device, 
                                                   const RECT* pSourceRect, 
                                                   const RECT* pDestRect, 
                                                   HWND hDestWindowOverride, 
                                                   const RGNDATA* pDirtyRegion);

    /**
     * @brief Hooked DirectX 9 Reset function
     * Handles device reset scenarios for ImGui
     * @param device DirectX 9 device pointer
     * @param pPresentationParameters Present parameters for device reset
     * @return Result from original Reset function
     */
    extern HRESULT STDMETHODCALLTYPE user_reset(IDirect3DDevice9* device, 
                                                 D3DPRESENT_PARAMETERS* pPresentationParameters);

    /**
     * @brief Custom window procedure for handling input
     * Processes ImGui input and forwards messages to the game
     * @param hWnd Window handle
     * @param uMsg Message type
     * @param wParam WPARAM parameter
     * @param lParam LPARAM parameter
     * @return Result of message processing
     */
    extern LRESULT STDMETHODCALLTYPE user_wndproc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    /**
     * @brief Render the overlay interface using ImGui
     * Called from the Present hook to draw all overlay elements
     */
    extern FORCEINLINE void draw_interface();
}