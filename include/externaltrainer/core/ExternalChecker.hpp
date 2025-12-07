#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <functional>

namespace externaltrainer {
namespace core {

/**
 * External game checker - checks game state WITHOUT injection
 */
class ExternalChecker {
public:
    ExternalChecker(const std::string& processName);
    
    // Check if game is ready for injection
    bool IsGameReady();
    
    // Get detailed status
    struct GameStatus {
        bool processRunning;
        bool windowExists;
        bool windowResponsive;
        bool openGLLoaded;
        int moduleCount;
        DWORD processId;
        HWND windowHandle;
        std::string statusMessage;
    };
    
    GameStatus GetStatus();
    
    // Wait until game is ready
    bool WaitUntilReady(int timeoutSeconds, std::function<void(const std::string&)> callback = nullptr);

private:
    std::string m_processName;
    DWORD m_processId;
    HWND m_windowHandle;
    
    bool CheckProcess();
    bool CheckWindow();
    bool CheckWindowResponsive();
    bool CheckModules(int& moduleCount, bool& hasOpenGL);
};

} // namespace core
} // namespace externaltrainer

