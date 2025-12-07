#include "../../include/externaltrainer/core/ExternalChecker.hpp"
#include <tlhelp32.h>
#include <thread>
#include <chrono>
#include <iostream>

namespace externaltrainer {
namespace core {

ExternalChecker::ExternalChecker(const std::string& processName)
    : m_processName(processName)
    , m_processId(0)
    , m_windowHandle(nullptr)
{
}

bool ExternalChecker::CheckProcess()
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
                m_processId = pe32.th32ProcessID;
                CloseHandle(hSnapshot);
                return true;
            }
        } while (Process32Next(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
    m_processId = 0;
    return false;
}

bool ExternalChecker::CheckWindow()
{
    m_windowHandle = FindWindowA(nullptr, "AssaultCube");
    return m_windowHandle != nullptr;
}

bool ExternalChecker::CheckWindowResponsive()
{
    if (!m_windowHandle) return false;
    
    LRESULT result;
    return SendMessageTimeout(m_windowHandle, WM_NULL, 0, 0, 
                             SMTO_ABORTIFHUNG | SMTO_BLOCK, 
                             1000, (PDWORD_PTR)&result) != 0;
}

bool ExternalChecker::CheckModules(int& moduleCount, bool& hasOpenGL)
{
    if (!m_processId) return false;
    
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, m_processId);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return false;
    }

    MODULEENTRY32 me32;
    me32.dwSize = sizeof(MODULEENTRY32);
    
    moduleCount = 0;
    hasOpenGL = false;
    
    if (Module32First(hSnapshot, &me32)) {
        do {
            moduleCount++;
            std::string moduleName = me32.szModule;
            if (moduleName.find("opengl32.dll") != std::string::npos) {
                hasOpenGL = true;
            }
        } while (Module32Next(hSnapshot, &me32));
    }
    
    CloseHandle(hSnapshot);
    return true;
}

ExternalChecker::GameStatus ExternalChecker::GetStatus()
{
    GameStatus status = {};
    
    status.processRunning = CheckProcess();
    status.processId = m_processId;
    
    if (!status.processRunning) {
        status.statusMessage = "Game not running";
        return status;
    }
    
    status.windowExists = CheckWindow();
    status.windowHandle = m_windowHandle;
    
    if (!status.windowExists) {
        status.statusMessage = "Window not found";
        return status;
    }
    
    status.windowResponsive = CheckWindowResponsive();
    
    if (!status.windowResponsive) {
        status.statusMessage = "Window not responsive";
        return status;
    }
    
    bool hasOpenGL = false;
    if (CheckModules(status.moduleCount, hasOpenGL)) {
        status.openGLLoaded = hasOpenGL;
        
        if (status.moduleCount < 50) {
            status.statusMessage = "Modules loading...";
        } else {
            status.statusMessage = "Game ready!";
        }
    } else {
        status.statusMessage = "Cannot enumerate modules";
    }
    
    return status;
}

bool ExternalChecker::IsGameReady()
{
    auto status = GetStatus();
    // Расслабляем критерий: главное чтобы процесс/окно живы и модулей достаточно
    // OpenGL может грузиться позже, поэтому не блокируем по нему
    return status.processRunning && 
           status.windowExists && 
           status.windowResponsive && 
           status.moduleCount >= 50; // было 30, увеличили для надежности
}

bool ExternalChecker::WaitUntilReady(int timeoutSeconds, std::function<void(const std::string&)> callback)
{
    auto startTime = std::chrono::steady_clock::now();
    
    while (true) {
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - startTime
        ).count();
        
        if (elapsed >= timeoutSeconds) {
            if (callback) callback("Timeout waiting for game");
            return false;
        }
        
        auto status = GetStatus();
        
        if (callback) {
            char msg[256];
            sprintf_s(msg, "%s (Modules: %d, OpenGL: %s, %llds/%ds)",
                     status.statusMessage.c_str(),
                     status.moduleCount,
                     status.openGLLoaded ? "YES" : "NO",
                     elapsed,
                     timeoutSeconds);
            callback(msg);
        }
        
        if (IsGameReady()) {
            if (callback) callback("Game is ready for injection! (OpenGL optional)");
            return true;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
}

} // namespace core
} // namespace externaltrainer

