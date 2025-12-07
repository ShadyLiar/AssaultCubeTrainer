#include "../../include/externaltrainer/core/GameLoader.hpp"
#include "../../include/externaltrainer/core/ExternalChecker.hpp"
#include "../../include/externaltrainer/utils/config.hpp"
#include "../../include/externaltrainer/utils/LoaderLogger.hpp"
#include <tlhelp32.h>
#include <iostream>
#include <thread>
#include <chrono>

using namespace externaltrainer;

namespace externaltrainer {
namespace core {

GameLoader::GameLoader(const std::string& gamePath, const std::string& processName)
    : m_gamePath(gamePath)
    , m_processName(processName)
    , m_processId(0)
    , m_hProcess(nullptr)
    , m_hWindow(nullptr)
    , m_state(State::IDLE)
{
}

GameLoader::~GameLoader()
{
    if (m_hProcess) {
        CloseHandle(m_hProcess);
    }
}

void GameLoader::SetState(State state, const std::string& message)
{
    m_state = state;
    if (m_callback) {
        m_callback(state, message);
    }
}

void GameLoader::SetError(const std::string& error)
{
    m_lastError = error;
    m_state = State::FAILED;
    if (m_callback) {
        m_callback(State::FAILED, error);
    }
}

bool GameLoader::IsGameRunning() const
{
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return false;
    }

    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);

    if (Process32First(hSnapshot, &pe32)) {
        do {
            if (m_processName == pe32.szExeFile) {
                CloseHandle(hSnapshot);
                return true;
            }
        } while (Process32Next(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
    return false;
}

DWORD GameLoader::GetGameProcessId() const
{
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }

    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);

    if (Process32First(hSnapshot, &pe32)) {
        do {
            if (m_processName == pe32.szExeFile) {
                DWORD pid = pe32.th32ProcessID;
                CloseHandle(hSnapshot);
                return pid;
            }
        } while (Process32Next(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
    return 0;
}

HWND GameLoader::GetGameWindow() const
{
    return FindWindowA(nullptr, "AssaultCube");
}

bool GameLoader::LaunchGame()
{
    SetState(State::LAUNCHING_GAME, "Launching game...");

    STARTUPINFOA si = { sizeof(si) };
    PROCESS_INFORMATION pi = { 0 };

    // Normalize path to backslashes
    auto normalize = [](std::string s) {
        for (auto& ch : s) if (ch == '/') ch = '\\';
        return s;
    };
    std::string gamePathNorm = normalize(m_gamePath);

    // Determine working directory:
    // exeDir = folder of ac_client.exe (bin_win32)
    // gameDir = parent of exeDir (root of game)
    std::string exeDir = gamePathNorm;
    auto pos = exeDir.find_last_of("\\/");
    if (pos != std::string::npos) {
        exeDir = exeDir.substr(0, pos);
    } else {
        exeDir = ".";
    }
    std::string gameDir = exeDir;
    pos = gameDir.find_last_of("\\/");
    if (pos != std::string::npos) {
        gameDir = gameDir.substr(0, pos);
    }

    // Ensure game exists
    if (GetFileAttributesA(gamePathNorm.c_str()) == INVALID_FILE_ATTRIBUTES) {
        char errorMsg[256];
        sprintf_s(errorMsg, "Game exe not found at %s", gamePathNorm.c_str());
        SetError(errorMsg);
        return false;
    }

    // Build command line (quoted path)
    std::string cmdLine = "\"" + gamePathNorm + "\" ";
    cmdLine += config::loader::GAME_LAUNCH_ARGS;

    if (!CreateProcessA(
            gamePathNorm.c_str(),
            cmdLine.data(),
            nullptr,
            nullptr,
            FALSE,
            0,
            nullptr,
            gameDir.c_str(), // set working directory
            &si,
            &pi)) {
        char errorMsg[256];
        sprintf_s(errorMsg, "Failed to launch game. Error code: %lu", GetLastError());
        SetError(errorMsg);
        return false;
    }

    m_processId = pi.dwProcessId;
    m_hProcess = pi.hProcess;
    
    CloseHandle(pi.hThread);

    char msg[256];
    sprintf_s(msg, "Game process started (PID: %lu)", m_processId);
    SetState(State::LAUNCHING_GAME, msg);
    return true;
}

bool GameLoader::WaitForProcess(int timeoutSeconds)
{
    SetState(State::WAITING_FOR_PROCESS, "Waiting for game process...");

    auto startTime = std::chrono::steady_clock::now();
    
    while (true) {
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - startTime
        ).count();
        
        if (elapsed >= timeoutSeconds) {
            SetError("Timeout waiting for game process");
            return false;
        }

        m_processId = GetGameProcessId();
        if (m_processId != 0) {
            m_hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, m_processId);
            if (m_hProcess) {
                char msg[256];
                sprintf_s(msg, "Game process found (PID: %lu)", m_processId);
                SetState(State::WAITING_FOR_PROCESS, msg);
                return true;
            }
        }

        char msg[256];
        sprintf_s(msg, "Waiting for process... (%llds / %ds)", elapsed, timeoutSeconds);
        SetState(State::WAITING_FOR_PROCESS, msg);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

bool GameLoader::WaitForWindow(int timeoutSeconds)
{
    SetState(State::WAITING_FOR_WINDOW, "Waiting for game window...");

    auto startTime = std::chrono::steady_clock::now();
    
    while (true) {
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - startTime
        ).count();
        
        if (elapsed >= timeoutSeconds) {
            SetError("Timeout waiting for game window");
            return false;
        }

        m_hWindow = GetGameWindow();
        if (m_hWindow) {
            SetState(State::WAITING_FOR_WINDOW, "Game window found! Checking if responsive...");
            
            // Wait for window to become responsive
            bool windowResponsive = false;
            for (int i = 0; i < 10; ++i) {
                LRESULT result;
                if (SendMessageTimeout(m_hWindow, WM_NULL, 0, 0, 
                                      SMTO_ABORTIFHUNG | SMTO_BLOCK, 
                                      1000, (PDWORD_PTR)&result) != 0) {
                    windowResponsive = true;
                    break;
                }
                SetState(State::WAITING_FOR_WINDOW, "Window not responsive yet, waiting...");
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
            
            if (!windowResponsive) {
                SetError("Window is not responsive");
                return false;
            }
            
            SetState(State::WAITING_FOR_WINDOW, "Window is responsive!");
            
            // Additional wait for window to be fully loaded
            SetState(State::WAITING_FOR_WINDOW, "Waiting for window to fully initialize...");
            std::this_thread::sleep_for(std::chrono::milliseconds(
                config::loader::WINDOW_WAIT_DELAY_MS
            ));
            
            SetState(State::WAITING_FOR_WINDOW, "Window is ready!");
            return true;
        }

        char msg[256];
        sprintf_s(msg, "Waiting for window... (%llds / %ds)", elapsed, timeoutSeconds);
        SetState(State::WAITING_FOR_WINDOW, msg);
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

bool GameLoader::WaitForModules(int timeoutSeconds)
{
    SetState(State::WAITING_FOR_MODULES, "Waiting for game modules to load...");

    if (!m_processId) {
        SetError("Process not running");
        return false;
    }

    auto startTime = std::chrono::steady_clock::now();
    
    // Wait for OpenGL and other critical modules
    while (true) {
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - startTime
        ).count();
        
        if (elapsed >= timeoutSeconds) {
            SetError("Timeout waiting for game modules");
            return false;
        }

        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, m_processId);
        if (hSnapshot != INVALID_HANDLE_VALUE) {
            MODULEENTRY32 me32;
            me32.dwSize = sizeof(MODULEENTRY32);
            
            bool hasOpenGL = false;
            bool hasSDL = false;
            int moduleCount = 0;
            
            if (Module32First(hSnapshot, &me32)) {
                do {
                    moduleCount++;
                    std::string moduleName = me32.szModule;
                    
                    // Check for critical modules
                    if (moduleName.find("opengl32.dll") != std::string::npos) {
                        hasOpenGL = true;
                    }
                    if (moduleName.find("SDL") != std::string::npos) {
                        hasSDL = true;
                    }
                } while (Module32Next(hSnapshot, &me32));
            }
            
            CloseHandle(hSnapshot);
            
            // Wait for at least 30 modules, OpenGL, and optionally SDL
            if (moduleCount >= 30 && hasOpenGL) {
                char msg[256];
                sprintf_s(msg, "Game modules loaded (%d modules, OpenGL: %s, SDL: %s)", 
                         moduleCount, hasOpenGL ? "YES" : "NO", hasSDL ? "YES" : "NO");
                SetState(State::WAITING_FOR_MODULES, msg);
                
                // Additional delay for game to fully initialize
                SetState(State::READY_TO_INJECT, "All modules loaded. Waiting for game to stabilize...");
                std::this_thread::sleep_for(std::chrono::milliseconds(
                    config::loader::POST_LAUNCH_DELAY_MS
                ));
                
                SetState(State::READY_TO_INJECT, "Game fully initialized. Ready to inject.");
                return true;
            }
            
            char msg[256];
            sprintf_s(msg, "Loading modules... (%d modules, OpenGL: %s, %llds / %ds)", 
                     moduleCount, hasOpenGL ? "YES" : "NO", elapsed, timeoutSeconds);
            SetState(State::WAITING_FOR_MODULES, msg);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

bool GameLoader::InjectDLL(const std::string& dllPath)
{
    SetState(State::INJECTING, "Injecting DLL...");

    if (!m_hProcess) {
        SetError("Process handle not available");
        return false;
    }

    // Allocate memory in target process
    SIZE_T dllPathSize = dllPath.length() + 1;
    LPVOID pRemoteMemory = VirtualAllocEx(m_hProcess, nullptr, dllPathSize, 
                                          MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!pRemoteMemory) {
        SetError("Failed to allocate memory in target process");
        return false;
    }

    // Write DLL path to target process memory
    if (!WriteProcessMemory(m_hProcess, pRemoteMemory, dllPath.c_str(), dllPathSize, nullptr)) {
        SetError("Failed to write DLL path to target process");
        VirtualFreeEx(m_hProcess, pRemoteMemory, 0, MEM_RELEASE);
        return false;
    }

    // Get LoadLibraryA address
    HMODULE hKernel32 = GetModuleHandleA("kernel32.dll");
    LPVOID pLoadLibrary = (LPVOID)GetProcAddress(hKernel32, "LoadLibraryA");
    if (!pLoadLibrary) {
        SetError("Failed to get LoadLibraryA address");
        VirtualFreeEx(m_hProcess, pRemoteMemory, 0, MEM_RELEASE);
        return false;
    }

    // Create remote thread to load DLL
    HANDLE hThread = CreateRemoteThread(m_hProcess, nullptr, 0, 
                                       (LPTHREAD_START_ROUTINE)pLoadLibrary, 
                                       pRemoteMemory, 0, nullptr);
    if (!hThread) {
        SetError("Failed to create remote thread");
        VirtualFreeEx(m_hProcess, pRemoteMemory, 0, MEM_RELEASE);
        return false;
    }

    SetState(State::INJECTING, "Waiting for DLL to load...");

    // Wait for thread to complete
    WaitForSingleObject(hThread, INFINITE);

    // Get thread exit code (DLL module handle)
    DWORD threadExitCode;
    GetExitCodeThread(hThread, &threadExitCode);

    // Clean up
    CloseHandle(hThread);
    VirtualFreeEx(m_hProcess, pRemoteMemory, 0, MEM_RELEASE);

    if (threadExitCode == 0) {
        SetError("DLL injection failed (LoadLibrary returned NULL)");
        return false;
    }

    SetState(State::COMPLETED, "DLL injected successfully!");
    return true;
}

bool GameLoader::LaunchAndInject(const std::string& dllPath, ProgressCallback callback)
{
    m_callback = callback;
    m_state = State::IDLE;
    m_lastError.clear();

    LoaderLogger::Log("Starting LaunchAndInject sequence...");

    // Step 1: Launch game if not running
    if (!IsGameRunning()) {
        LoaderLogger::Log("Game not running - launching with working directory fix");
        if (!LaunchGame()) {
            return false;
        }
    } else {
        SetState(State::LAUNCHING_GAME, "Game already running");
        LoaderLogger::Log("Game already running, proceed to readiness checks");
    }

    // Step 2: Wait for process (should be quick, game already running)
    if (!WaitForProcess(30)) {
        return false;
    }

    // Give the game a moment to spin up before external checks
    //std::this_thread::sleep_for(std::chrono::milliseconds(2000));

    LoaderLogger::Log("Using ExternalChecker to verify game readiness...");

    // Step 3-4: Use ExternalChecker to verify game is FULLY ready
    ExternalChecker checker(m_processName);
    SetState(State::WAITING_FOR_MODULES, "Checking game readiness (external)...");
    
    if (!checker.WaitUntilReady(60, [this](const std::string& msg) {
        LoaderLogger::Log("External check: %s", msg.c_str());
        SetState(State::WAITING_FOR_MODULES, msg);
    })) {
        SetError("Game not ready after timeout");
        return false;
    }

    // Additional safety delay
    SetState(State::READY_TO_INJECT, "Game verified ready. Final safety delay...");
    LoaderLogger::Log("Game ready! Waiting additional %d ms for safety...", 
                     config::loader::POST_LAUNCH_DELAY_MS);
    std::this_thread::sleep_for(std::chrono::milliseconds(
        config::loader::POST_LAUNCH_DELAY_MS
    ));

    // Step 5: Inject DLL
    LoaderLogger::Log("Starting DLL injection...");
    if (!InjectDLL(dllPath)) {
        return false;
    }

    LoaderLogger::Log("Injection sequence complete!");
    return true;
}

} // namespace core
} // namespace externaltrainer
