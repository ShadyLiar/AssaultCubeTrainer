#pragma once

#include "IGameObject.hpp"
#include "../memory/InternalMemory.hpp"
#include "../utils/Offsets.hpp"

namespace trainer {
namespace game {

/**
 * @brief Represents the local player in the game
 * 
 * Single Responsibility: accessing local player data
 */
class LocalPlayer : public IGameObject {
public:
    LocalPlayer() = default;
    explicit LocalPlayer(uintptr_t address) : m_address(address) {}
    
    bool IsValid() const override { return m_address != 0; }
    uintptr_t GetAddress() const override { return m_address; }
    
    Vec3 GetPosition() const override;
    
    // Player-specific methods
    int GetHealth() const;
    void SetHealth(int value);
    
    int GetArmor() const;
    void SetArmor(int value);
    
    void SetAddress(uintptr_t address) { m_address = address; }
    
private:
    template<typename T>
    T Read(uintptr_t offset) const {
        return memory::InternalMemory::Instance().Read<T>(m_address + offset);
    }
    
    template<typename T>
    void Write(uintptr_t offset, T value) {
        memory::InternalMemory::Instance().Write<T>(m_address + offset, value);
    }
    
    uintptr_t m_address = 0;
};

} // namespace game
} // namespace trainer

