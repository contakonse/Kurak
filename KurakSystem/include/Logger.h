#pragma once

#include "Common.h"
#include <string>
#include <memory>
#include <mutex>

namespace Kurak {

    enum class LogLevel {
        Trace = 0,
        Debug = 1,
        Info = 2,
        Warning = 3,
        Error = 4,
        Fatal = 5
    };

    class KURAK_API Logger {
    public:
        static Logger& GetInstance();
        
        // Configuration
        void SetLevel(LogLevel level);
        void SetConsoleOutput(bool enabled);
        
        // Logging methods
        void Trace(const std::string& component, const std::string& message);
        void Debug(const std::string& component, const std::string& message);
        void Info(const std::string& component, const std::string& message);
        void Warning(const std::string& component, const std::string& message);
        void Error(const std::string& component, const std::string& message);
        void Fatal(const std::string& component, const std::string& message);
        
        // Generic logging method
        void Log(LogLevel level, const std::string& component, const std::string& message);

    private:
        class Impl;
        std::unique_ptr<Impl> m_impl;
        
        Logger();
        ~Logger();
        
        // Prevent copying
        Logger(const Logger&) = delete;
        Logger& operator=(const Logger&) = delete;
    };

    // Convenience macros
    #define KURAK_LOG_TRACE(component, message) Logger::GetInstance().Trace(component, message)
    #define KURAK_LOG_DEBUG(component, message) Logger::GetInstance().Debug(component, message)
    #define KURAK_LOG_INFO(component, message) Logger::GetInstance().Info(component, message)
    #define KURAK_LOG_WARNING(component, message) Logger::GetInstance().Warning(component, message)
    #define KURAK_LOG_ERROR(component, message) Logger::GetInstance().Error(component, message)
    #define KURAK_LOG_FATAL(component, message) Logger::GetInstance().Fatal(component, message)
}
