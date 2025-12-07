#pragma once

#include "../base/Feature.hpp"
#include "../../game/GameWorld.hpp"
#include <imgui.h>

namespace trainer {
namespace features {

/**
 * @brief Infinite Armor - keeps armor at max
 * 
 * Simple memory manipulation feature
 */
class InfiniteArmor : public Feature {
public:
    InfiniteArmor() : Feature("Infinite Armor", "Keeps armor at maximum value") {}
    
    void Update(float deltaTime) override {
        auto* player = game::GameWorld::Instance().GetLocalPlayer();
        if (player && player->IsValid()) {
            player->SetArmor(m_armorValue);
        }
    }
    
    void RenderUI() override {
        ImGui::SliderInt("Armor Value", &m_armorValue, 1, 9999);
    }
    
private:
    int m_armorValue = 999;
};

} // namespace features
} // namespace trainer
