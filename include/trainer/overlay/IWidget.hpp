#pragma once

#include <string>

namespace trainer {
namespace overlay {

/**
 * @brief Interface for UI widgets (Single Responsibility: rendering only)
 * 
 * Each widget handles its own ImGui rendering
 */
class IWidget {
public:
    virtual ~IWidget() = default;
    
    /// Render the widget (called each frame when visible)
    virtual void Render() = 0;
    
    /// Get widget name for identification
    virtual const char* GetName() const = 0;
    
    /// Check if widget should be rendered
    virtual bool IsVisible() const = 0;
    
    /// Set widget visibility
    virtual void SetVisible(bool visible) = 0;
};

} // namespace overlay
} // namespace trainer

