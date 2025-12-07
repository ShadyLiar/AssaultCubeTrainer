#pragma once
#include <string>
#include <fstream>
#include <iostream>
#include <ctime>
#include <cstdarg>
#include <windows.h>

namespace externaltrainer {

class LoaderLogger {
public:
    static void Init(const std::string& logPath) {
        GetInstance().m_logPath = logPath;
        GetInstance().Log("===========================================");
        GetInstance().Log("LOADER STARTED");
        GetInstance().Log("===========================================");
    }
    
    static void Log(const char* format, ...) {
        char buffer[2048];
        va_list args;
        va_start(args, format);
        vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        
        GetInstance().WriteLog(buffer);
    }
    
private:
    LoaderLogger() {}
    
    static LoaderLogger& GetInstance() {
        static LoaderLogger instance;
        return instance;
    }
    
    void WriteLog(const std::string& message) {
        // Console output
        std::cout << "[Loader] " << message << std::endl;
        
        // File output
        if (!m_logPath.empty()) {
            std::ofstream file(m_logPath, std::ios::app);
            if (file.is_open()) {
                time_t now = time(0);
                struct tm timeinfo;
                localtime_s(&timeinfo, &now);
                char timestamp[26];
                strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &timeinfo);
                
                file << "[" << timestamp << "] [LOADER] " << message << std::endl;
                file.flush();
                file.close();
            }
        }
    }
    
    std::string m_logPath;
};

} // namespace externaltrainer

