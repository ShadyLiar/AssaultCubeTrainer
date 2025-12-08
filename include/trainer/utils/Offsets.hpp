#pragma once

#include <cstdint>

namespace trainer {
namespace offsets {

// ============================================================================
// STATIC POINTERS (relative to module base)
// ============================================================================

namespace statics {
    constexpr uintptr_t LOCAL_PLAYER_PTR = 0x10F4F4;
} // namespace statics

// ============================================================================
// LOCAL PLAYER OFFSETS (relative to player struct)
// ============================================================================

namespace player {
    constexpr uintptr_t POSITION_X = 0x34;
    constexpr uintptr_t POSITION_Y = 0x38;
    constexpr uintptr_t POSITION_Z = 0x3C;
    
    // PlayerInfo pointer (points to FPlayerInfo struct)
    constexpr uintptr_t PLAYER_INFO_PTR = 0xEC;
    
    constexpr uintptr_t HEALTH = 0xF8;
    constexpr uintptr_t ARMOR = 0xFC;
    constexpr uintptr_t CURRENT_WEAPON = 0x374;
} // namespace player

// ============================================================================
// PLAYER INFO OFFSETS (relative to PlayerInfo struct)
// ============================================================================

namespace playerinfo {
    constexpr uintptr_t HEALTH = 0x04;  // Health in PlayerInfo (used in damage func)
    constexpr uintptr_t NAME = 0x225;
    constexpr uintptr_t TEAM = 0x32C;
} // namespace playerinfo

// ============================================================================
// WEAPON OFFSETS (relative to weapon struct)
// ============================================================================

namespace weapon {
    constexpr uintptr_t AMMO = 0x0;
    constexpr uintptr_t MAGAZINE = 0x4;
    constexpr uintptr_t WEAPON_ID = 0x8;
} // namespace weapon

// ============================================================================
// FUNCTION OFFSETS (relative to module base)
// ============================================================================

namespace functions {
    // Damage function: sub [ebx+04], edi at ac_client.exe+29D1F
    // ebx = PlayerInfo*, edi = damage amount
    constexpr uintptr_t DAMAGE_FUNCTION = 0x29D1F;
    
    // Spawn position hooks - these fstp instructions set player coordinates
    // Original: fstp dword ptr [ebp+04] (3 bytes each)
    // ebp points to player position struct
    constexpr uintptr_t SPAWN_SET_X = 0x2642A;  // fstp dword ptr [ebp+04]
    constexpr uintptr_t SPAWN_SET_Y = 0x26439;  // fstp dword ptr [ebp+08]  
    constexpr uintptr_t SPAWN_SET_Z = 0x26448;  // fstp dword ptr [ebp+0C]
    
    // Bytes after each spawn fstp for return addresses
    // +2642A has 4 more bytes of movsx before next instruction
    constexpr size_t SPAWN_X_HOOK_SIZE = 7;  // fstp(3) + movsx(4)
    constexpr size_t SPAWN_YZ_HOOK_SIZE = 7; // fstp(3) + movsx(4) for Y, fstp(3)+movsx(4) for Z
} // namespace functions

} // namespace offsets
} // namespace trainer
