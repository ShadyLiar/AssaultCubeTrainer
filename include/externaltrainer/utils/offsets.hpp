#pragma once

#include <cstdint>
#include <vector>

namespace externaltrainer {
namespace offsets {

// ============================================================================
// LOCAL PLAYER OFFSETS
// ============================================================================

namespace localplayer {
    // Position (Vec3: x, y, z)
    constexpr uintptr_t POSITION = 0x34;
    
    // FPlayerInfo pointer
    constexpr uintptr_t PLAYER_INFO_PTR = 0xEC;
    
    // Health
    constexpr uintptr_t HEALTH = 0xF8;
    
    // Armor
    constexpr uintptr_t ARMOR = 0xFC;
    
    // Weapon
    constexpr uintptr_t CURRENT_WEAPON = 0x374;
} // namespace localplayer

// ============================================================================
// PLAYER INFO OFFSETS
// ============================================================================

namespace playerinfo {
    // Health in FPlayerInfo structure
    constexpr uintptr_t HEALTH = 0x0C;
    
    // Name
    constexpr uintptr_t NAME = 0x225;
    
    // Team
    constexpr uintptr_t TEAM = 0x32C;
} // namespace playerinfo

// ============================================================================
// GAME MODE OFFSETS
// ============================================================================

namespace gamemode {
    // GameMode pointer (static)
    constexpr uintptr_t GAME_MODE_PTR = 0x10F4F4;
    
    // LocalPlayer pointer (static)
    constexpr uintptr_t LOCAL_PLAYER_PTR = 0x10F4F4;
} // namespace gamemode

// ============================================================================
// WEAPON OFFSETS
// ============================================================================

namespace weapon {
    // Ammo
    constexpr uintptr_t AMMO = 0x0;
    
    // Magazine
    constexpr uintptr_t MAGAZINE = 0x4;
    
    // Weapon ID
    constexpr uintptr_t WEAPON_ID = 0x8;
} // namespace weapon

} // namespace offsets
} // namespace externaltrainer
