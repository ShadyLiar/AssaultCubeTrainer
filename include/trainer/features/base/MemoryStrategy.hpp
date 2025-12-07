#pragma once

#include "../interfaces/IFeatureStrategy.hpp"

namespace trainer {
namespace features {

/**
 * @brief Base class for memory-based strategies
 * 
 * Per-frame memory manipulation
 */
class MemoryStrategy : public IFeatureStrategy {
public:
    MemoryStrategy(const char* name, const char* description)
        : m_name(name), m_description(description) {}
    
    const char* GetName() const override { return m_name.c_str(); }
    const char* GetDescription() const override { return m_description.c_str(); }
    Type GetType() const override { return Type::Memory; }
    
    bool OnActivate() override { return true; }
    void OnDeactivate() override {}
    
protected:
    std::string m_name;
    std::string m_description;
};

} // namespace features
} // namespace trainer

