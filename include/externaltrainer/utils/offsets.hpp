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
    constexpr uintptr_t PLAYER_INFO_PTR = 0xEC;
    constexpr uintptr_t HEALTH = 0xF8;
    constexpr uintptr_t ARMOR = 0xFC;
    constexpr uintptr_t PREVIOUS_WEAPON = 0x374;
    constexpr uintptr_t CURRENT_WEAPON = 0x378;
    constexpr uintptr_t NEXT_WEAPON = 0x37C;

    constexpr uintptr_t WeaponDataBase = 0x34C;
} // namespace localplayer

// ============================================================================
// PLAYER INFO OFFSETS
// ============================================================================

namespace playerinfo {
    // Health in FPlayerInfo structure
    constexpr uintptr_t HEALTH = 0x0C;
    constexpr uintptr_t NAME = 0x225;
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

    constexpr uintptr_t MAX_PLAYERS = 0x8;
    constexpr uintptr_t CURRENT_PLAYER_COUNT = 0xC;
    
} // namespace gamemode

// ============================================================================
// WEAPON OFFSETS
// ============================================================================

namespace weapon {

    constexpr uintptr_t WEAPON_ID = 0x4;
    constexpr uintptr_t SHOOTER_PTR = 0x8;
    constexpr uintptr_t WEAPON_INFO_PTR = 0xC;
    constexpr uintptr_t AMMO_INFO_PTR = 0x10;
    constexpr uintptr_t COUNTSHOOTING = 0x1C;


} // namespace weapon

} // namespace offsets
} // namespace externaltrainer

namespace weapon_info 
{
    constexpr uintptr_t WEAPON_NAME = 0x0;

}

namespace ammo_info 
{
    constexpr uintptr_t WEAPON_NAME = 0x0;

}