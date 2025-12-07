#include "../../../include/trainer/hooks/WglSwapBuffersHook.hpp"
#include "../../../include/trainer/utils/Logger.hpp"
#include <detours.h>

namespace trainer {
namespace hooks {

WglSwapBuffersHook::WglSwapBuffersFunc WglSwapBuffersHook::s_original = nullptr;
WglSwapBuffersHook* WglSwapBuffersHook::s_instance = nullptr;

WglSwapBuffersHook::WglSwapBuffersHook()
{
    s_instance = this;
}

WglSwapBuffersHook::~WglSwapBuffersHook()
{
    Uninstall();
    s_instance = nullptr;
}

bool WglSwapBuffersHook::Install()
{
    if (m_installed) return true;
    
    HMODULE hOpenGL = GetModuleHandleA("opengl32.dll");
    if (!hOpenGL) {
        utils::Logger::Log("[WglSwapBuffersHook] opengl32.dll not loaded");
        return false;
    }
    
    s_original = (WglSwapBuffersFunc)GetProcAddress(hOpenGL, "wglSwapBuffers");
    if (!s_original) {
        utils::Logger::Log("[WglSwapBuffersHook] wglSwapBuffers not found");
        return false;
    }
    
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    DetourAttach(&(PVOID&)s_original, HookedWglSwapBuffers);
    
    if (DetourTransactionCommit() != NO_ERROR) {
        utils::Logger::Log("[WglSwapBuffersHook] Detour attach failed");
        return false;
    }
    
    m_installed = true;
    return true;
}

void WglSwapBuffersHook::Uninstall()
{
    if (!m_installed) return;
    
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    DetourDetach(&(PVOID&)s_original, HookedWglSwapBuffers);
    DetourTransactionCommit();
    
    m_installed = false;
}

BOOL WINAPI WglSwapBuffersHook::HookedWglSwapBuffers(HDC hDc)
{
    if (s_instance && s_instance->m_renderCallback) {
        s_instance->m_renderCallback();
    }
    
    return s_original(hDc);
}

} // namespace hooks
} // namespace trainer

