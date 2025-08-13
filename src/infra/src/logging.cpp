#include "eyehealth/infra/logging.h"
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>

namespace eyehealth::infra {

std::shared_ptr<spdlog::logger> Logger::s_logger;

void Logger::Initialize(spdlog::level::level_enum log_level, const std::string& log_file_path) {
    std::vector<spdlog::sink_ptr> sinks;
    
    // Console sink with colors
    auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
    console_sink->set_level(log_level);
    console_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] [%t] %v");
    sinks.push_back(console_sink);
    
    // Optional file sink
    if (!log_file_path.empty()) {
        auto file_sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(log_file_path, true);
        file_sink->set_level(spdlog::level::trace);  // Log everything to file
        file_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] [%t] %v");
        sinks.push_back(file_sink);
    }
    
    // Create multi-sink logger
    s_logger = std::make_shared<spdlog::logger>("eyehealth", sinks.begin(), sinks.end());
    s_logger->set_level(log_level);
    s_logger->flush_on(spdlog::level::warn);  // Auto-flush on warnings and errors
    
    // Register as default logger
    spdlog::set_default_logger(s_logger);
    
    EH_INFO("Logger initialized with level: {}", spdlog::level::to_string_view(log_level));
}

std::shared_ptr<spdlog::logger> Logger::GetLogger() {
    return s_logger;
}

void Logger::Shutdown() {
    if (s_logger) {
        EH_INFO("Shutting down logging system");
        s_logger->flush();
        spdlog::shutdown();
        s_logger.reset();
    }
}

} // namespace eyehealth::infra
