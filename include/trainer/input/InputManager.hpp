#pragma once

#include "IInputListener.hpp"
#include <vector>
#include <memory>
#include <algorithm>

namespace trainer {
namespace input {

/**
 * @brief Manages input distribution to listeners
 * 
 * Single Responsibility: routing input to registered listeners
 * Open/Closed: new listeners can be added without modification
 */
class InputManager {
public:
    static InputManager& Instance();
    
    /// Register an input listener
    void AddListener(IInputListener* listener);
    
    /// Remove a listener
    void RemoveListener(IInputListener* listener);
    
    /// Process an input message, returns true if consumed
    bool ProcessInput(UINT msg, WPARAM wParam, LPARAM lParam);
    
private:
    InputManager() = default;
    
    std::vector<IInputListener*> m_listeners;
    
    void SortListeners();
};

} // namespace input
} // namespace trainer

