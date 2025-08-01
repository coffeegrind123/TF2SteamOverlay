/**
 * @file PatternScanner.h
 * @brief Pattern scanning utilities for memory pattern matching
 * @author learn_more (original), TF2 Steam Overlay Hook Team (modifications)
 * @version 2.0.0
 * @date 2025-01-08
 * 
 * Original implementation by learn_more: https://github.com/learn-more/findpattern-bench
 * Modified for improved readability and professional coding standards
 */

#pragma once

#include <cstdint>
#include <psapi.h>

/**
 * @brief Pattern scanning utilities
 */
namespace PatternScanning {
    /**
     * @brief Check if a character is within a specific range
     * @param x Character to check
     * @param a Lower bound
     * @param b Upper bound
     * @return true if character is in range
     */
    constexpr bool IsInRange(char x, char a, char b) {
        return (x >= a && x <= b);
    }

    /**
     * @brief Convert hex character to numeric value
     * @param x Hex character
     * @return Numeric value (0-15)
     */
    constexpr uint8_t GetBits(char x) {
        if (IsInRange((x & (~0x20)), 'A', 'F')) {
            return (x & (~0x20)) - 'A' + 0xA;
        }
        if (IsInRange(x, '0', '9')) {
            return x - '0';
        }
        return 0;
    }

    /**
     * @brief Convert two hex characters to a byte value
     * @param x Pointer to two hex characters
     * @return Byte value
     */
    constexpr uint8_t GetByte(const char* x) {
        return (GetBits(x[0]) << 4) | GetBits(x[1]);
    }
}

/**
 * @brief Find a pattern in memory within specified address range
 * @param startAddress Starting address to search from
 * @param endAddress Ending address to search to
 * @param targetPattern Pattern string (e.g., "48 8B 05 ? ? ? ?")
 * @return Address of first pattern match, or 0 if not found
 */
inline uintptr_t FindPattern(uintptr_t startAddress, uintptr_t endAddress, const char* targetPattern) {
    const char* pattern = targetPattern;
    uintptr_t firstMatch = 0;

    for (uintptr_t position = startAddress; position < endAddress; position++) {
        if (!*pattern) {
            return firstMatch;
        }

        const uint8_t patternByte = *reinterpret_cast<const uint8_t*>(pattern);
        const uint8_t memoryByte = *reinterpret_cast<const uint8_t*>(position);

        bool isMatch = (patternByte == '?') || (memoryByte == PatternScanning::GetByte(pattern));

        if (isMatch) {
            if (!firstMatch) {
                firstMatch = position;
            }

            if (!pattern[2]) {
                return firstMatch;
            }

            pattern += (patternByte != '?') ? 3 : 2;
        } else {
            pattern = targetPattern;
            firstMatch = 0;
        }
    }

    return 0;
}

/**
 * @brief Find a pattern within a specific module
 * @param moduleName Name of the module to search in (e.g., "gameoverlayrenderer64.dll")
 * @param targetPattern Pattern string (e.g., "48 8B 05 ? ? ? ?")
 * @return Address of first pattern match, or 0 if not found
 */
inline uintptr_t FindPattern(const char* moduleName, const char* targetPattern) {
    HMODULE moduleHandle = GetModuleHandleA(moduleName);
    if (!moduleHandle) {
        return 0;
    }

    MODULEINFO moduleInfo = {};
    if (!GetModuleInformation(GetCurrentProcess(), moduleHandle, &moduleInfo, sizeof(MODULEINFO))) {
        return 0;
    }

    const uintptr_t startAddress = reinterpret_cast<uintptr_t>(moduleInfo.lpBaseOfDll);
    const uintptr_t endAddress = startAddress + moduleInfo.SizeOfImage;

    return FindPattern(startAddress, endAddress, targetPattern);
}