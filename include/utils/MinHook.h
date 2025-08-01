/**
 * @file MinHook.h
 * @brief MinHook wrapper interface for TF2 Steam Overlay
 * @author TF2 Steam Overlay Team
 * @version 2.0.0
 * @date 2025-01-08
 * 
 * MinHook - The Minimalistic API Hooking Library for x64/x86
 * Copyright (C) 2009-2017 Tsuda Kageyu.
 * All rights reserved.
 */

#pragma once

// Include original MinHook header
#include "MinHook.h"

namespace TF2Overlay {
    namespace Utils {
        /**
         * @brief MinHook wrapper class for safe hook management
         */
        class HookManager {
        public:
            /**
             * @brief Initialize MinHook library
             * @return true if initialization was successful
             */
            static bool Initialize();

            /**
             * @brief Uninitialize MinHook library
             * @return true if uninitialization was successful
             */
            static bool Uninitialize();

            /**
             * @brief Create a hook for the specified target function
             * @param pTarget A pointer to the target function
             * @param pDetour A pointer to the detour function
             * @param ppOriginal A pointer to the trampoline function
             * @return true if hook creation was successful
             */
            static bool CreateHook(LPVOID pTarget, LPVOID pDetour, LPVOID* ppOriginal);

            /**
             * @brief Enable a hook for the specified target function
             * @param pTarget A pointer to the target function
             * @return true if hook enabling was successful
             */
            static bool EnableHook(LPVOID pTarget);

            /**
             * @brief Disable a hook for the specified target function
             * @param pTarget A pointer to the target function
             * @return true if hook disabling was successful
             */
            static bool DisableHook(LPVOID pTarget);

            /**
             * @brief Remove a hook for the specified target function
             * @param pTarget A pointer to the target function
             * @return true if hook removal was successful
             */
            static bool RemoveHook(LPVOID pTarget);

            /**
             * @brief Enable all created hooks
             * @return true if all hooks were enabled successfully
             */
            static bool EnableAllHooks();

            /**
             * @brief Disable all created hooks
             * @return true if all hooks were disabled successfully
             */
            static bool DisableAllHooks();

            /**
             * @brief Check if MinHook is initialized
             * @return true if initialized
             */
            static bool IsInitialized();

        private:
            static bool s_initialized;
        };

        /**
         * @brief RAII wrapper for automatic hook management
         */
        class ScopedHook {
        public:
            /**
             * @brief Constructor - creates and enables hook
             * @param pTarget Target function to hook
             * @param pDetour Detour function
             * @param ppOriginal Pointer to store original function
             */
            ScopedHook(LPVOID pTarget, LPVOID pDetour, LPVOID* ppOriginal);

            /**
             * @brief Destructor - automatically disables and removes hook
             */
            ~ScopedHook();

            /**
             * @brief Check if hook was created successfully
             * @return true if hook is valid
             */
            bool IsValid() const;

            /**
             * @brief Enable the hook
             * @return true if successful
             */
            bool Enable();

            /**
             * @brief Disable the hook
             * @return true if successful
             */
            bool Disable();

        private:
            LPVOID m_pTarget;
            bool m_bValid;
            bool m_bEnabled;
        };
    }
}