#pragma once

#include "LocalPlayer.hpp"
#include "../memory/InternalMemory.hpp"
#include "../utils/Offsets.hpp"

namespace trainer {
namespace game {

/**
 * @brief Central access point for game objects
 * 
 * Single Responsibility: managing game objects
 */
class GameWorld {
public:
    static GameWorld& Instance();
    
    /// Update game world state (call each frame)
    void Update();
    
    /// Get the local player (may be invalid if not in game)
    LocalPlayer* GetLocalPlayer();
    
private:
    GameWorld() = default;
    
    LocalPlayer m_localPlayer;
};

} // namespace game
} // namespace trainer

