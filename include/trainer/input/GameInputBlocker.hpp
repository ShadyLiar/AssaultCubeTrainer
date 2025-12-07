#pragma once

#include "IInputListener.hpp"
#include <functional>

namespace trainer {
namespace input {

/**
 * @brief Blocks input from reaching the game when UI is active
 * 
 * Single Responsibility: only blocking game input
 * Uses callback to check if blocking should be active
 */
class GameInputBlocker : public IInputListener {
public:
    using ShouldBlockCallback = std::function<bool()>;
    
    GameInputBlocker();
    ~GameInputBlocker() override = default;
    
    bool OnInput(UINT msg, WPARAM wParam, LPARAM lParam) override;
    int GetPriority() const override { return 1000; } // High priority - blocks before others
    
    /// Set callback to determine if blocking is active
    void SetBlockingCallback(ShouldBlockCallback callback) { m_shouldBlock = callback; }
    
    /// Check if currently blocking
    bool IsBlocking() const { return m_shouldBlock && m_shouldBlock(); }
    
private:
    ShouldBlockCallback m_shouldBlock;
};

} // namespace input
} // namespace trainer

