/**
 * @file logging.h
 * @brief Centralized logging interface for EyeHealth application
 * 
 * Provides RAII-based logging with multiple sinks and configurable levels.
 * Thread-safe by design using spdlog backend.
 */

#pragma once

#include <spdlog/spdlog.h>
#include <memory>
#include <string>

namespace eyehealth::infra {

/**
 * @brief Singleton logging manager for application-wide logging
 * 
 * Configures spdlog with console and file sinks, manages log levels,
 * and provides convenient macros for structured logging.
 */
class Logger {
public:
    /**
     * @brief Initialize the global logger instance
     * @param log_level Minimum log level (trace, debug, info, warn, error, critical)
     * @param log_file_path Optional file path for persistent logging
     */
    static void Initialize(spdlog::level::level_enum log_level = spdlog::level::info,
                          const std::string& log_file_path = "");
    
    /**
     * @brief Get the global logger instance
     * @return Shared pointer to the configured logger
     */
    static std::shared_ptr<spdlog::logger> GetLogger();
    
    /**
     * @brief Shutdown logging system cleanly
     */
    static void Shutdown();

private:
    static std::shared_ptr<spdlog::logger> s_logger;
};

} // namespace eyehealth::infra

// Convenience macros for structured logging
#define EH_TRACE(...)    if(eyehealth::infra::Logger::GetLogger()) eyehealth::infra::Logger::GetLogger()->trace(__VA_ARGS__)
#define EH_DEBUG(...)    if(eyehealth::infra::Logger::GetLogger()) eyehealth::infra::Logger::GetLogger()->debug(__VA_ARGS__)
#define EH_INFO(...)     if(eyehealth::infra::Logger::GetLogger()) eyehealth::infra::Logger::GetLogger()->info(__VA_ARGS__)
#define EH_WARN(...)     if(eyehealth::infra::Logger::GetLogger()) eyehealth::infra::Logger::GetLogger()->warn(__VA_ARGS__)
#define EH_ERROR(...)    if(eyehealth::infra::Logger::GetLogger()) eyehealth::infra::Logger::GetLogger()->error(__VA_ARGS__)
#define EH_CRITICAL(...) if(eyehealth::infra::Logger::GetLogger()) eyehealth::infra::Logger::GetLogger()->critical(__VA_ARGS__)
