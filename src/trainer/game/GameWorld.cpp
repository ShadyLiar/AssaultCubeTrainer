#include "../../../include/trainer/game/GameWorld.hpp"

namespace trainer {
namespace game {

GameWorld& GameWorld::Instance()
{
    static GameWorld instance;
    return instance;
}

void GameWorld::Update()
{
    auto& memory = memory::InternalMemory::Instance();
    uintptr_t moduleBase = memory.GetModuleBase();
    
    // Read local player pointer
    uintptr_t playerPtr = memory.Read<uintptr_t>(moduleBase + offsets::statics::LOCAL_PLAYER_PTR);
    m_localPlayer.SetAddress(playerPtr);
}

LocalPlayer* GameWorld::GetLocalPlayer()
{
    if (m_localPlayer.IsValid()) {
        return &m_localPlayer;
    }
    return nullptr;
}

} // namespace game
} // namespace trainer

