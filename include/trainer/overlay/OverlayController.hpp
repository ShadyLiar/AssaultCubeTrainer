#pragma once

#include "IWidget.hpp"
#include "../input/IInputListener.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <vector>
#include <memory>

namespace trainer {
namespace overlay {

/**
 * @brief Controls the overlay visibility and manages widgets
 * 
 * Single Responsibility: overlay state and widget orchestration
 * Open/Closed: new widgets can be added without modification
 */
class OverlayController : public input::IInputListener {
public:
    static OverlayController& Instance();
    
    /// Initialize the overlay with game window
    bool Initialize(HWND hwnd);
    
    /// Shutdown the overlay
    void Shutdown();
    
    /// Render all visible widgets
    void Render();
    
    /// Add a widget
    void AddWidget(std::unique_ptr<IWidget> widget);
    
    /// Check if overlay is visible
    bool IsVisible() const { return m_visible; }
    
    /// Set overlay visibility
    void SetVisible(bool visible);
    
    /// Toggle visibility
    void Toggle() { SetVisible(!m_visible); }
    
    /// Set toggle key
    void SetToggleKey(int key) { m_toggleKey = key; }
    
    // IInputListener implementation
    bool OnInput(UINT msg, WPARAM wParam, LPARAM lParam) override;
    int GetPriority() const override { return 500; } // Medium priority
    
private:
    OverlayController() = default;
    
    void UpdateCursorState();
    
    std::vector<std::unique_ptr<IWidget>> m_widgets;
    bool m_visible = true;
    bool m_initialized = false;
    int m_toggleKey = VK_INSERT;
    HCURSOR m_cursor = nullptr;
};

} // namespace overlay
} // namespace trainer

