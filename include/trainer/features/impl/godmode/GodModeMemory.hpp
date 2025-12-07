#pragma once

#include "../../base/MemoryStrategy.hpp"
#include "../../../game/GameWorld.hpp"
#include <imgui.h>

namespace trainer {
namespace features {

/**
 * @brief Memory-based God Mode - continuously sets health to max
 * 
 * Pros: Simple, reliable
 * Cons: Health visually fluctuates, detectable by anti-cheat
 */
class GodModeMemory : public MemoryStrategy {
public:
    GodModeMemory() 
        : MemoryStrategy("Memory Write", "Continuously writes max health (simple but detectable)") 
    {}
    
    void Update(float deltaTime) override {
        auto* player = game::GameWorld::Instance().GetLocalPlayer();
        if (player && player->IsValid()) {
            player->SetHealth(m_healthValue);
        }
    }
    
    void RenderUI() override {
        ImGui::SliderInt("Health Value", &m_healthValue, 1, 9999);
    }
    
private:
    int m_healthValue = 999;
};

} // namespace features
} // namespace trainer

