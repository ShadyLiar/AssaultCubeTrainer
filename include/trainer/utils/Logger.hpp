#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdarg>

namespace trainer {
namespace utils {

/**
 * @brief Simple logger using OutputDebugString
 * 
 * Single Responsibility: only logging
 */
class Logger {
public:
    static void Log(const char* format, ...) {
        char buffer[1024];
        va_list args;
        va_start(args, format);
        vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        
        OutputDebugStringA(buffer);
        OutputDebugStringA("\n");
    }
    
    static void LogToFile(const char* filename, const char* format, ...) {
        char buffer[1024];
        va_list args;
        va_start(args, format);
        vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        
        FILE* file = fopen(filename, "a");
        if (file) {
            fprintf(file, "%s\n", buffer);
            fclose(file);
        }
    }
};

} // namespace utils
} // namespace trainer

