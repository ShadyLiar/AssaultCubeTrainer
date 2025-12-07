#include "../../../include/trainer/memory/InternalMemory.hpp"

namespace trainer {
namespace memory {

InternalMemory& InternalMemory::Instance()
{
    static InternalMemory instance;
    return instance;
}

uintptr_t InternalMemory::GetModuleBase() const
{
    if (m_cachedBase == 0) {
        m_cachedBase = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
    }
    return m_cachedBase;
}

uintptr_t InternalMemory::GetModuleBase(const char* moduleName) const
{
    return reinterpret_cast<uintptr_t>(GetModuleHandleA(moduleName));
}

} // namespace memory
} // namespace trainer

