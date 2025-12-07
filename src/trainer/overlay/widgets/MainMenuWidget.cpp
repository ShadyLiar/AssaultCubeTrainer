#include "../../../../include/trainer/overlay/widgets/MainMenuWidget.hpp"
#include "../../../../include/trainer/features/FeatureManager.hpp"
#include "../../../../include/trainer/features/interfaces/IRenderable.hpp"
#include "../../../../include/trainer/game/GameWorld.hpp"
#include "../../../../include/trainer/core/Application.hpp"
#include <imgui.h>

namespace trainer {
namespace overlay {
namespace widgets {

MainMenuWidget::MainMenuWidget()
{
}

void MainMenuWidget::Render()
{
    ImGui::SetNextWindowSize(ImVec2(350, 400), ImGuiCond_FirstUseEver);
    
    if (ImGui::Begin(m_title.c_str(), &m_visible, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Internal Trainer v2.0");
        ImGui::Separator();
        
        // Player Info Section
        if (ImGui::CollapsingHeader("Player Info", ImGuiTreeNodeFlags_DefaultOpen)) {
            auto& world = game::GameWorld::Instance();
            auto* player = world.GetLocalPlayer();
            
            if (player && player->IsValid()) {
                auto pos = player->GetPosition();
                ImGui::Text("Position: %.2f, %.2f, %.2f", pos.x, pos.y, pos.z);
                ImGui::Text("Health: %d", player->GetHealth());
                ImGui::Text("Armor: %d", player->GetArmor());
            } else {
                ImGui::TextColored(ImVec4(1, 0.5f, 0, 1), "Player not found");
                ImGui::Text("Join a game to see stats");
            }
        }
        
        ImGui::Separator();
        
        // Features Section
        if (ImGui::CollapsingHeader("Features", ImGuiTreeNodeFlags_DefaultOpen)) {
            auto& featureManager = features::FeatureManager::Instance();
            
            for (auto* feature : featureManager.GetFeatures()) {
                bool enabled = feature->IsEnabled();
                
                // Show hook indicator for hook-based features
                if (feature->HasHooks()) {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.5f, 0.8f, 1.0f, 1.0f));
                    ImGui::Text("[H]");
                    ImGui::PopStyleColor();
                    ImGui::SameLine();
                }
                
                if (ImGui::Checkbox(feature->GetName(), &enabled)) {
                    feature->SetEnabled(enabled);
                }
                
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s", feature->GetDescription());
                }
                
                // Render feature-specific UI if enabled and has UI
                if (enabled && feature->HasUI()) {
                    ImGui::Indent();
                    // Safe cast - HasUI() guarantees IRenderable
                    if (auto* renderable = dynamic_cast<features::IRenderable*>(feature)) {
                        renderable->RenderUI();
                    }
                    ImGui::Unindent();
                }
            }
        }
        
        ImGui::Separator();
        
        // Detach Section
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.6f, 0.2f, 0.2f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.8f, 0.3f, 0.3f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.9f, 0.1f, 0.1f, 1.0f));
        
        if (ImGui::Button("Unload Trainer", ImVec2(-1, 0))) {
            ImGui::OpenPopup("Confirm Unload");
        }
        
        ImGui::PopStyleColor(3);
        
        // Confirmation popup
        if (ImGui::BeginPopupModal("Confirm Unload", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Are you sure you want to unload the trainer?");
            ImGui::Text("You can inject it again without restarting the game.");
            ImGui::Separator();
            
            if (ImGui::Button("Yes, Unload", ImVec2(120, 0))) {
                core::Application::Instance().RequestDetach();
                ImGui::CloseCurrentPopup();
            }
            
            ImGui::SameLine();
            
            if (ImGui::Button("Cancel", ImVec2(120, 0))) {
                ImGui::CloseCurrentPopup();
            }
            
            ImGui::EndPopup();
        }
        
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1), "Press INSERT to toggle menu");
        ImGui::TextColored(ImVec4(0.4f, 0.4f, 0.4f, 1), "[H] = Hook-based feature");
    }
    ImGui::End();
}

} // namespace widgets
} // namespace overlay
} // namespace trainer
