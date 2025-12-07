#pragma once

#include "../interfaces/IFeature.hpp"
#include "../interfaces/IFeatureStrategy.hpp"
#include "../interfaces/IUpdatable.hpp"
#include "../interfaces/IRenderable.hpp"
#include "../../utils/Logger.hpp"
#include <vector>
#include <memory>
#include <imgui.h>

namespace trainer {
namespace features {

/**
 * @brief Feature that supports multiple implementation strategies
 * 
 * Strategy Pattern implementation
 * Open/Closed: new strategies without modifying this class
 * Single Responsibility: manages strategies, delegates work
 */
class StrategyFeature : public IFeature, public IUpdatable, public IRenderable {
public:
    StrategyFeature(const char* name, const char* description)
        : m_name(name), m_description(description) {}
    
    virtual ~StrategyFeature() {
        if (m_enabled && m_activeStrategy) {
            m_activeStrategy->OnDeactivate();
        }
    }
    
    // IFeature
    const char* GetName() const override { return m_name.c_str(); }
    const char* GetDescription() const override { return m_description.c_str(); }
    bool IsEnabled() const override { return m_enabled; }
    
    void SetEnabled(bool enabled) override {
        if (m_enabled == enabled) return;
        
        if (enabled) {
            // Activate current strategy
            if (m_activeStrategy) {
                if (!m_activeStrategy->OnActivate()) {
                    utils::Logger::Log("[StrategyFeature] Failed to activate strategy");
                    return;
                }
            }
        } else {
            // Deactivate current strategy
            if (m_activeStrategy) {
                m_activeStrategy->OnDeactivate();
            }
        }
        
        m_enabled = enabled;
    }
    
    bool HasUpdate() const override { 
        return m_activeStrategy && 
               (m_activeStrategy->GetType() == IFeatureStrategy::Type::Memory ||
                m_activeStrategy->GetType() == IFeatureStrategy::Type::Hybrid);
    }
    bool HasUI() const override { return true; }
    bool HasHooks() const override {
        return m_activeStrategy &&
               (m_activeStrategy->GetType() == IFeatureStrategy::Type::Hook ||
                m_activeStrategy->GetType() == IFeatureStrategy::Type::Hybrid);
    }
    
    // IUpdatable
    void Update(float deltaTime) override {
        if (m_enabled && m_activeStrategy) {
            m_activeStrategy->Update(deltaTime);
        }
    }
    
    // IRenderable
    void RenderUI() override {
        // Strategy selector (only if multiple strategies)
        if (m_strategies.size() > 1) {
            ImGui::Text("Implementation:");
            
            for (size_t i = 0; i < m_strategies.size(); ++i) {
                auto* strategy = m_strategies[i].get();
                bool isActive = (m_activeStrategyIndex == i);
                
                // Type indicator
                const char* typeIcon = "";
                switch (strategy->GetType()) {
                    case IFeatureStrategy::Type::Memory: typeIcon = "[M]"; break;
                    case IFeatureStrategy::Type::Hook:   typeIcon = "[H]"; break;
                    case IFeatureStrategy::Type::Hybrid: typeIcon = "[MH]"; break;
                }
                
                ImGui::PushStyleColor(ImGuiCol_Text, 
                    strategy->GetType() == IFeatureStrategy::Type::Hook ? 
                    ImVec4(0.5f, 0.8f, 1.0f, 1.0f) : ImVec4(0.8f, 0.8f, 0.5f, 1.0f));
                ImGui::Text("%s", typeIcon);
                ImGui::PopStyleColor();
                ImGui::SameLine();
                
                if (ImGui::RadioButton(strategy->GetName(), isActive)) {
                    if (!isActive) {
                        SwitchStrategy(i);
                    }
                }
                
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s", strategy->GetDescription());
                }
            }
            
            ImGui::Separator();
        }
        
        // Strategy-specific UI
        if (m_activeStrategy) {
            // Status indicator for hook strategies
            if (m_activeStrategy->GetType() == IFeatureStrategy::Type::Hook ||
                m_activeStrategy->GetType() == IFeatureStrategy::Type::Hybrid) {
                if (m_activeStrategy->IsWorking()) {
                    ImGui::TextColored(ImVec4(0, 1, 0, 1), "Hook active");
                } else {
                    ImGui::TextColored(ImVec4(1, 0.3f, 0, 1), "Hook failed!");
                }
            }
            
            m_activeStrategy->RenderUI();
        }
    }
    
    /// Get number of available strategies
    size_t GetStrategyCount() const { return m_strategies.size(); }
    
    /// Get current strategy index
    size_t GetActiveStrategyIndex() const { return m_activeStrategyIndex; }
    
protected:
    /// Add a strategy (call in constructor)
    void AddStrategy(std::unique_ptr<IFeatureStrategy> strategy) {
        m_strategies.push_back(std::move(strategy));
        if (m_strategies.size() == 1) {
            m_activeStrategy = m_strategies[0].get();
            m_activeStrategyIndex = 0;
        }
    }
    
    /// Switch to a different strategy
    void SwitchStrategy(size_t index) {
        if (index >= m_strategies.size()) return;
        if (index == m_activeStrategyIndex) return;
        
        bool wasEnabled = m_enabled;
        
        // Deactivate old strategy
        if (wasEnabled && m_activeStrategy) {
            m_activeStrategy->OnDeactivate();
        }
        
        // Switch
        m_activeStrategyIndex = index;
        m_activeStrategy = m_strategies[index].get();
        
        // Activate new strategy
        if (wasEnabled && m_activeStrategy) {
            if (!m_activeStrategy->OnActivate()) {
                utils::Logger::Log("[StrategyFeature] Failed to activate new strategy, disabling");
                m_enabled = false;
            }
        }
    }
    
    std::string m_name;
    std::string m_description;
    bool m_enabled = false;
    
    std::vector<std::unique_ptr<IFeatureStrategy>> m_strategies;
    IFeatureStrategy* m_activeStrategy = nullptr;
    size_t m_activeStrategyIndex = 0;
};

} // namespace features
} // namespace trainer

