#pragma once

#include <string>
#include <winuser.h>

namespace externaltrainer {
namespace config {

// ============================================================================
// GAME CONFIGURATION
// ============================================================================

namespace game {
    // Game executable information
    constexpr const char* PROCESS_NAME = "ac_client.exe";
    constexpr const char* GAME_PATH = "D:/AssaultCubeGame/bin_win32/ac_client.exe";
    constexpr const char* GAME_TITLE = "AssaultCube";
    
    // Game base address (will be detected at runtime for internal cheat)
    constexpr uintptr_t BASE_ADDRESS = 0x00400000;
} // namespace game

// ============================================================================
// GAME LOADER CONFIGURATION
// ============================================================================

namespace loader {
    // Maximum time to wait for game initialization (seconds)
    constexpr int MAX_WAIT_SECONDS = 60; // Увеличим до 60 секунд
    
    // Interval between initialization checks (milliseconds)
    constexpr int CHECK_INTERVAL_MS = 500;
    
    // Delay after game launch before injection (milliseconds)
    constexpr int POST_LAUNCH_DELAY_MS = 1; // 10 секунд после загрузки модулей
    
    // Wait for game window to be fully responsive
    constexpr int WINDOW_WAIT_DELAY_MS = 1; // 5 секунд после отклика окна
    
    // Log file name (will be created in loader directory)
    constexpr const char* LOG_FILE_NAME = "trainer_log.txt";

    // Launch arguments for game (as in official start script)
    // Example: bin_win32\\ac_client.exe "--home=?MYDOCUMENTS?\\AssaultCube_v1.2" --init
    constexpr const char* GAME_LAUNCH_ARGS = "--home=?MYDOCUMENTS?\\AssaultCube_v1.2 --init";
} // namespace loader

// ============================================================================
// OVERLAY CONFIGURATION
// ============================================================================

namespace overlay {
    // Menu toggle key (VK codes)
    constexpr int TOGGLE_KEY = VK_INSERT; // INSERT key
    
    // Menu styling
    namespace style {
        constexpr float WINDOW_WIDTH = 400.0f;
        constexpr float WINDOW_HEIGHT = 300.0f;
        constexpr float WINDOW_ALPHA = 0.9f;
    } // namespace style
} // namespace overlay

// ============================================================================
// TRAINER CORE CONFIGURATION
// ============================================================================

namespace trainer {
    // Update tick rate (how often to update RemoteObjects)
    constexpr float TICK_RATE = 1.0f; // seconds
    
    // Enable debug output
    constexpr bool DEBUG_OUTPUT = true;
    
    // Enable verbose logging
    constexpr bool VERBOSE_LOGGING = false;
} // namespace trainer

// ============================================================================
// MEMORY CONFIGURATION
// ============================================================================

namespace memory {
    // Internal cheat: read memory directly (no ReadProcessMemory needed)
    constexpr bool INTERNAL_MODE = true;
    
    // Enable memory safety checks
    constexpr bool ENABLE_SAFETY_CHECKS = true;
} // namespace memory

} // namespace config
} // namespace externaltrainer

