#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "../../include/trainer/core/Application.hpp"
#include "../../include/trainer/utils/Logger.hpp"

DWORD WINAPI InitThread(LPVOID lpParam)
{
    trainer::utils::Logger::Log("[DllMain] Init thread started");
    
    // Wait for game to fully initialize
    Sleep(2000);
    
    trainer::utils::Logger::Log("[DllMain] Initializing application...");
    
    if (!trainer::core::Application::Instance().Initialize()) {
        trainer::utils::Logger::Log("[DllMain] ERROR: Failed to initialize application");
        return 1;
    }
    
    trainer::utils::Logger::Log("[DllMain] Application initialized successfully");
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        trainer::utils::Logger::Log("[DllMain] DLL_PROCESS_ATTACH");
        
        // Store module handle for later detach
        trainer::core::Application::Instance().SetModuleHandle(hModule);
        
        CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr);
        break;
        
    case DLL_PROCESS_DETACH:
        trainer::utils::Logger::Log("[DllMain] DLL_PROCESS_DETACH");
        trainer::core::Application::Instance().Shutdown();
        break;
    }
    return TRUE;
}

