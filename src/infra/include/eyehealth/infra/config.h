/**
 * @file config.h
 * @brief JSON-based configuration management
 * 
 * Provides type-safe configuration loading/saving with default values
 * and validation. Supports nested configuration sections.
 */

#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <filesystem>
#include <optional>

namespace eyehealth::infra {

/**
 * @brief Configuration management with JSON persistence
 * 
 * Thread-safe configuration store that handles loading, saving, and
 * providing typed access to configuration values with defaults.
 */
class Config {
public:
    /**
     * @brief Load configuration from JSON file
     * @param config_path Path to configuration file
     * @return True on success, false on error (check GetLastError())
     */
    static bool Load(const std::filesystem::path& config_path);
    
    /**
     * @brief Save current configuration to file
     * @return True on success, false on error (check GetLastError())
     */
    static bool Save();
    
    /**
     * @brief Get configuration value with type safety and defaults
     * @tparam T Value type (must be JSON-serializable)
     * @param key Dot-separated key path (e.g., "vision.camera_index")
     * @param default_value Default if key doesn't exist
     * @return Configuration value or default
     */
    template<typename T>
    static T Get(const std::string& key, const T& default_value = T{});
    
    /**
     * @brief Set configuration value with type safety
     * @tparam T Value type (must be JSON-serializable)
     * @param key Dot-separated key path
     * @param value New value to set
     */
    template<typename T>
    static void Set(const std::string& key, const T& value);
    
    /**
     * @brief Check if configuration key exists
     * @param key Dot-separated key path
     * @return True if key exists
     */
    static bool Has(const std::string& key);
    
    /**
     * @brief Reset to default configuration
     */
    static void Reset();
    
    /**
     * @brief Get last error message from Load/Save operations
     * @return Error message or empty string if no error
     */
    static const std::string& GetLastError();

private:
    static nlohmann::json GetDefaults();
    static nlohmann::json* GetNestedValue(const std::string& key, bool create = false);
    
    static nlohmann::json s_config;
    static std::filesystem::path s_config_path;
    static std::mutex s_config_mutex;
    static std::string s_last_error;
};

// Template implementations
template<typename T>
T Config::Get(const std::string& key, const T& default_value) {
    std::lock_guard<std::mutex> lock(s_config_mutex);
    auto* value = GetNestedValue(key, false);
    
    if (!value || value->is_null()) {
        return default_value;
    }
    
    try {
        return value->get<T>();
    } catch (const nlohmann::json::exception&) {
        return default_value;
    }
}

template<typename T>
void Config::Set(const std::string& key, const T& value) {
    std::lock_guard<std::mutex> lock(s_config_mutex);
    auto* config_value = GetNestedValue(key, true);
    if (config_value) {
        *config_value = value;
    }
}

} // namespace eyehealth::infra
