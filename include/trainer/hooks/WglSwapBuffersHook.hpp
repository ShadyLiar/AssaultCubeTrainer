#pragma once

#include "IHook.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <functional>

namespace trainer {
namespace hooks {

/**
 * @brief Hook for wglSwapBuffers (OpenGL rendering)
 * 
 * Single Responsibility: only hooks wglSwapBuffers
 * Uses callback for actual rendering logic (Dependency Inversion)
 */
class WglSwapBuffersHook : public IHook {
public:
    using RenderCallback = std::function<void()>;
    
    WglSwapBuffersHook();
    ~WglSwapBuffersHook() override;
    
    bool Install() override;
    void Uninstall() override;
    bool IsInstalled() const override { return m_installed; }
    const char* GetName() const override { return "WglSwapBuffersHook"; }
    
    /// Set callback to be called on each frame
    void SetRenderCallback(RenderCallback callback) { m_renderCallback = callback; }
    
private:
    static BOOL WINAPI HookedWglSwapBuffers(HDC hDc);
    
    using WglSwapBuffersFunc = BOOL(WINAPI*)(HDC);
    static WglSwapBuffersFunc s_original;
    static WglSwapBuffersHook* s_instance;
    
    RenderCallback m_renderCallback;
    bool m_installed = false;
};

} // namespace hooks
} // namespace trainer

