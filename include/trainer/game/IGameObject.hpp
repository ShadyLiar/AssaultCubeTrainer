#pragma once

#include <cstdint>
#include "../core/Types.hpp"

namespace trainer {
namespace game {

/**
 * @brief Interface for game objects
 * 
 * Provides common interface for all in-game entities
 */
class IGameObject {
public:
    virtual ~IGameObject() = default;
    
    /// Check if the object is valid (memory address is valid)
    virtual bool IsValid() const = 0;
    
    /// Get the memory address of the object
    virtual uintptr_t GetAddress() const = 0;
    
    /// Get object position
    virtual Vec3 GetPosition() const = 0;
};

} // namespace game
} // namespace trainer

