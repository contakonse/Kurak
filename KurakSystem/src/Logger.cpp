#include "Logger.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <mutex>
#include <filesystem>

namespace Kurak {

    class Logger::Impl {
    public:
        std::mutex m_mutex;
        std::ofstream m_fileStream;
        LogLevel m_level;
        std::string m_logPath;
        bool m_consoleOutput;
        
        Impl() : m_level(LogLevel::Info), m_consoleOutput(true) {
            InitializeLogging();
        }
        
        ~Impl() {
            if (m_fileStream.is_open()) {
                m_fileStream.close();
            }
        }
        
        void InitializeLogging() {
            // Create logs directory
            std::filesystem::path logDir = GetLogDirectory();
            std::filesystem::create_directories(logDir);
            
            // Create log file path
            auto now = std::chrono::system_clock::now();
            auto time_t = std::chrono::system_clock::to_time_t(now);
            auto tm = *std::localtime(&time_t);
            
            std::stringstream ss;
            ss << std::put_time(&tm, "kurak_%Y%m%d.log");
            m_logPath = (logDir / ss.str()).string();
            
            // Open log file
            m_fileStream.open(m_logPath, std::ios::app);
        }
        
        std::filesystem::path GetLogDirectory() {
            std::string appData = GetEnvironmentVariable("APPDATA");
            if (appData.empty()) {
                appData = GetEnvironmentVariable("HOME");
            }
            
            std::filesystem::path logDir = appData;
            logDir /= "Kurak";
            logDir /= "logs";
            
            return logDir;
        }
        
        std::string GetEnvironmentVariable(const std::string& name) {
            const char* value = std::getenv(name.c_str());
            return value ? std::string(value) : std::string();
        }
        
        std::string GetCurrentTimestamp() {
            auto now = std::chrono::system_clock::now();
            auto time_t = std::chrono::system_clock::to_time_t(now);
            auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()) % 1000;
            
            auto tm = *std::localtime(&time_t);
            
            std::stringstream ss;
            ss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
            ss << "." << std::setfill('0') << std::setw(3) << ms.count();
            
            return ss.str();
        }
        
        std::string LogLevelToString(LogLevel level) {
            switch (level) {
                case LogLevel::Trace: return "TRACE";
                case LogLevel::Debug: return "DEBUG";
                case LogLevel::Info: return "INFO";
                case LogLevel::Warning: return "WARN";
                case LogLevel::Error: return "ERROR";
                case LogLevel::Fatal: return "FATAL";
                default: return "UNKNOWN";
            }
        }
        
        void WriteLog(LogLevel level, const std::string& component, const std::string& message) {
            std::lock_guard<std::mutex> lock(m_mutex);
            
            if (level < m_level) {
                return;
            }
            
            std::string timestamp = GetCurrentTimestamp();
            std::string levelStr = LogLevelToString(level);
            
            std::stringstream logLine;
            logLine << "[" << timestamp << "] [" << levelStr << "] [" << component << "] " << message;
            
            // Write to file with error handling
            if (m_fileStream.is_open()) {
                try {
                    m_fileStream << logLine.str() << std::endl;
                    m_fileStream.flush();
                    
                    // Check if file is getting too large and rotate if needed
                    if (m_fileStream.tellp() > 10 * 1024 * 1024) { // 10MB
                        RotateLogFile();
                    }
                } catch (const std::exception& e) {
                    std::cerr << "Failed to write to log file: " << e.what() << std::endl;
                }
            }
            
            // Write to console with error handling
            if (m_consoleOutput) {
                try {
                    std::cout << logLine.str() << std::endl;
                } catch (const std::exception& e) {
                    std::cerr << "Failed to write to console: " << e.what() << std::endl;
                }
            }
        }
        
        void RotateLogFile() {
            try {
                if (m_fileStream.is_open()) {
                    m_fileStream.close();
                }
                
                // Create backup of current log
                std::filesystem::path backupPath = m_logPath;
                backupPath.replace_extension(".old");
                
                if (std::filesystem::exists(m_logPath)) {
                    std::filesystem::rename(m_logPath, backupPath);
                }
                
                // Open new log file
                m_fileStream.open(m_logPath, std::ios::app);
            } catch (const std::exception& e) {
                std::cerr << "Failed to rotate log file: " << e.what() << std::endl;
            }
        }
    };

    Logger::Logger() : m_impl(std::make_unique<Impl>()) {}
    Logger::~Logger() = default;

    Logger& Logger::GetInstance() {
        static Logger instance;
        return instance;
    }

    void Logger::SetLevel(LogLevel level) {
        std::lock_guard<std::mutex> lock(m_impl->m_mutex);
        m_impl->m_level = level;
    }

    void Logger::SetConsoleOutput(bool enabled) {
        std::lock_guard<std::mutex> lock(m_impl->m_mutex);
        m_impl->m_consoleOutput = enabled;
    }

    void Logger::Trace(const std::string& component, const std::string& message) {
        m_impl->WriteLog(LogLevel::Trace, component, message);
    }

    void Logger::Debug(const std::string& component, const std::string& message) {
        m_impl->WriteLog(LogLevel::Debug, component, message);
    }

    void Logger::Info(const std::string& component, const std::string& message) {
        m_impl->WriteLog(LogLevel::Info, component, message);
    }

    void Logger::Warning(const std::string& component, const std::string& message) {
        m_impl->WriteLog(LogLevel::Warning, component, message);
    }

    void Logger::Error(const std::string& component, const std::string& message) {
        m_impl->WriteLog(LogLevel::Error, component, message);
    }

    void Logger::Fatal(const std::string& component, const std::string& message) {
        m_impl->WriteLog(LogLevel::Fatal, component, message);
    }

    void Logger::Log(LogLevel level, const std::string& component, const std::string& message) {
        m_impl->WriteLog(level, component, message);
    }
}
