#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace trainer {
namespace input {

/**
 * @brief Interface for components that want to receive input events
 * 
 * Follows Interface Segregation: only input handling, nothing else
 */
class IInputListener {
public:
    virtual ~IInputListener() = default;
    
    /**
     * @brief Handle a Windows message
     * @param msg The message type
     * @param wParam Additional message info
     * @param lParam Additional message info
     * @return true if the message was consumed and should not be passed to game
     */
    virtual bool OnInput(UINT msg, WPARAM wParam, LPARAM lParam) = 0;
    
    /// Get priority (higher = receives input first)
    virtual int GetPriority() const { return 0; }
};

} // namespace input
} // namespace trainer

