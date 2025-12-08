#include "../../../include/trainer/core/Application.hpp"
#include "../../../include/trainer/hooks/HookManager.hpp"
#include "../../../include/trainer/hooks/WglSwapBuffersHook.hpp"
#include "../../../include/trainer/hooks/WndProcHook.hpp"
#include "../../../include/trainer/input/InputManager.hpp"
#include "../../../include/trainer/input/GameInputBlocker.hpp"
#include "../../../include/trainer/overlay/OverlayController.hpp"
#include "../../../include/trainer/overlay/widgets/MainMenuWidget.hpp"
#include "../../../include/trainer/features/FeatureManager.hpp"
#include "../../../include/trainer/features/impl/godmode/GodMode.hpp"
#include "../../../include/trainer/features/impl/InfiniteArmor.hpp"
#include "../../../include/trainer/features/impl/zerospawn/ZeroSpawn.hpp"
#include "../../../include/trainer/game/GameWorld.hpp"
#include "../../../include/trainer/utils/Logger.hpp"

namespace trainer {
namespace core {

// Static input blocker instance (needs to outlive callbacks)
static input::GameInputBlocker s_inputBlocker;

Application& Application::Instance()
{
    static Application instance;
    return instance;
}

Application::~Application()
{
    Shutdown();
}

bool Application::Initialize()
{
    if (m_initialized) return true;
    
    utils::Logger::Log("[Application] Initializing...");
    
    QueryPerformanceFrequency(&m_frequency);
    QueryPerformanceCounter(&m_lastFrameTime);
    
    // Find game window
    if (!FindGameWindow()) {
        utils::Logger::Log("[Application] Failed to find game window");
        return false;
    }
    
    // Setup all subsystems
    SetupInput();
    SetupFeatures();
    SetupHooks();
    
    // Note: overlay is initialized on first render (needs OpenGL context)
    
    m_initialized = true;
    utils::Logger::Log("[Application] Initialization complete");
    return true;
}

void Application::Shutdown()
{
    if (!m_initialized) return;
    
    utils::Logger::Log("[Application] Shutting down...");
    
    hooks::HookManager::Instance().UninstallAll();
    overlay::OverlayController::Instance().Shutdown();
    
    m_initialized = false;
}

bool Application::FindGameWindow()
{
    for (int i = 0; i < 10; ++i) {
        m_gameWindow = FindWindowA(nullptr, "AssaultCube");
        if (m_gameWindow) {
            utils::Logger::Log("[Application] Game window found");
            return true;
        }
        utils::Logger::Log("[Application] Window not found, waiting... (%d/10)", i + 1);
        Sleep(500);
    }
    return false;
}

void Application::SetupHooks()
{
    auto& hookManager = hooks::HookManager::Instance();
    
    // WglSwapBuffers hook for rendering
    auto wglHook = std::make_unique<hooks::WglSwapBuffersHook>();
    wglHook->SetRenderCallback([this]() { OnFrame(); });
    hookManager.Register(std::move(wglHook));
    
    // WndProc hook for input
    auto wndProcHook = std::make_unique<hooks::WndProcHook>();
    wndProcHook->SetTargetWindow(m_gameWindow);
    wndProcHook->SetInputCallback([this](UINT msg, WPARAM wParam, LPARAM lParam) {
        return OnInput(msg, wParam, lParam);
    });
    hookManager.Register(std::move(wndProcHook));
    
    hookManager.InstallAll();
}

void Application::SetupInput()
{
    auto& inputManager = input::InputManager::Instance();
    
    // Setup input blocker - blocks game input when menu is open
    s_inputBlocker.SetBlockingCallback([]() {
        return overlay::OverlayController::Instance().IsVisible();
    });
    inputManager.AddListener(&s_inputBlocker);
    
    // Add overlay controller as input listener
    inputManager.AddListener(&overlay::OverlayController::Instance());
}

void Application::SetupOverlay()
{
    auto& overlay = overlay::OverlayController::Instance();
    
    if (!overlay.Initialize(m_gameWindow)) {
        utils::Logger::Log("[Application] Failed to initialize overlay");
        return;
    }
    
    // Add main menu widget
    auto mainMenu = std::make_unique<overlay::widgets::MainMenuWidget>();
    mainMenu->SetTitle("AssaultCube Trainer");
    overlay.AddWidget(std::move(mainMenu));
    
    overlay.SetToggleKey(VK_INSERT);
}

void Application::SetupFeatures()
{
    auto& featureManager = features::FeatureManager::Instance();
    
    featureManager.Register(std::make_unique<features::GodMode>());
    featureManager.Register(std::make_unique<features::InfiniteArmor>());
    featureManager.Register(std::make_unique<features::ZeroSpawn>());
}

void Application::OnFrame()
{
    // Calculate delta time
    LARGE_INTEGER currentTime;
    QueryPerformanceCounter(&currentTime);
    float deltaTime = static_cast<float>(currentTime.QuadPart - m_lastFrameTime.QuadPart) / m_frequency.QuadPart;
    m_lastFrameTime = currentTime;
    
    // Initialize overlay on first frame (needs OpenGL context)
    static bool overlayInitialized = false;
    if (!overlayInitialized) {
        SetupOverlay();
        overlayInitialized = true;
    }
    
    // Update game world
    game::GameWorld::Instance().Update();
    
    // Update features
    features::FeatureManager::Instance().Update(deltaTime);
    
    // Render overlay
    overlay::OverlayController::Instance().Render();
}

bool Application::OnInput(UINT msg, WPARAM wParam, LPARAM lParam)
{
    return input::InputManager::Instance().ProcessInput(msg, wParam, lParam);
}

void Application::RequestDetach()
{
    if (m_detachRequested) return;
    
    utils::Logger::Log("[Application] Detach requested");
    m_detachRequested = true;
    
    // Create thread to perform detach (can't unload from main thread)
    CreateThread(nullptr, 0, DetachThread, m_hModule, 0, nullptr);
}

DWORD WINAPI Application::DetachThread(LPVOID lpParam)
{
    HMODULE hModule = reinterpret_cast<HMODULE>(lpParam);
    
    utils::Logger::Log("[Application] Detach thread started");
    
    // Give time for current frame to finish
    Sleep(100);
    
    // Shutdown application
    Application::Instance().Shutdown();
    
    utils::Logger::Log("[Application] Unloading DLL...");
    
    // Unload DLL and exit thread
    FreeLibraryAndExitThread(hModule, 0);
    
    return 0;
}

} // namespace core
} // namespace trainer

