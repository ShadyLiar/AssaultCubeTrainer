#pragma once

#include "../IWidget.hpp"
#include "../../features/FeatureManager.hpp"
#include <string>

namespace trainer {
namespace overlay {
namespace widgets {

/**
 * @brief Main menu widget displaying trainer controls
 * 
 * Single Responsibility: rendering the main menu UI
 */
class MainMenuWidget : public IWidget {
public:
    MainMenuWidget();
    ~MainMenuWidget() override = default;
    
    void Render() override;
    const char* GetName() const override { return "MainMenu"; }
    bool IsVisible() const override { return m_visible; }
    void SetVisible(bool visible) override { m_visible = visible; }
    
    void SetTitle(const std::string& title) { m_title = title; }
    
private:
    bool m_visible = true;
    std::string m_title = "Trainer";
};

} // namespace widgets
} // namespace overlay
} // namespace trainer

