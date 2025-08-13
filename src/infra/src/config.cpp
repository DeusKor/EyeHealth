#include "eyehealth/infra/config.h"
#include <fstream>
#include <sstream>
#include <mutex>

namespace eyehealth::infra {

nlohmann::json Config::s_config;
std::filesystem::path Config::s_config_path;
std::mutex Config::s_config_mutex;
std::string Config::s_last_error;

bool Config::Load(const std::filesystem::path& config_path) {
    std::lock_guard<std::mutex> lock(s_config_mutex);
    
    s_config_path = config_path;
    s_last_error.clear();
    
    // Start with defaults
    s_config = GetDefaults();
    
    // If file doesn't exist, create it with defaults
    if (!std::filesystem::exists(config_path)) {
        // Create parent directories if needed
        if (auto parent = config_path.parent_path(); !parent.empty()) {
            std::error_code ec;
            std::filesystem::create_directories(parent, ec);
            if (ec) {
                s_last_error = "Failed to create config directory: " + ec.message();
                return false;
            }
        }
        
        // Save defaults to file
        std::ofstream file(config_path);
        if (!file) {
            s_last_error = "Failed to create config file: " + config_path.string();
            return false;
        }
        
        file << s_config.dump(2);  // Pretty-print with 2-space indentation
        return true;
    }
    
    // Load existing configuration
    std::ifstream file(config_path);
    if (!file) {
        s_last_error = "Failed to open config file: " + config_path.string();
        return false;
    }
    
    try {
        nlohmann::json loaded_config;
        file >> loaded_config;
        
        // Merge with defaults (loaded config takes precedence)
        s_config.merge_patch(loaded_config);
        
        return true;
    } catch (const nlohmann::json::parse_error& e) {
        s_last_error = "JSON parse error: " + std::string(e.what());
        return false;
    }
}

bool Config::Save() {
    std::lock_guard<std::mutex> lock(s_config_mutex);
    
    s_last_error.clear();
    
    if (s_config_path.empty()) {
        s_last_error = "No config file path set";
        return false;
    }
    
    std::ofstream file(s_config_path);
    if (!file) {
        s_last_error = "Failed to open config file for writing: " + s_config_path.string();
        return false;
    }
    
    file << s_config.dump(2);
    return true;
}

bool Config::Has(const std::string& key) {
    std::lock_guard<std::mutex> lock(s_config_mutex);
    return GetNestedValue(key, false) != nullptr;
}

void Config::Reset() {
    std::lock_guard<std::mutex> lock(s_config_mutex);
    s_config = GetDefaults();
}

const std::string& Config::GetLastError() {
    std::lock_guard<std::mutex> lock(s_config_mutex);
    return s_last_error;
}

nlohmann::json Config::GetDefaults() {
    return nlohmann::json{
        {"vision", {
            {"camera_index", 0},
            {"fps_limit", 30},
            {"min_face_size", 100},
            {"ear_threshold", 0.25},
            {"blink_duration_ms", 150},
            {"closed_eye_threshold_ms", 1000}
        }},
        {"wellness", {
            {"min_blink_rate_per_minute", 12},
            {"break_interval_minutes", 20},
            {"break_duration_seconds", 20},
            {"look_distance_feet", 20}
        }},
        {"ui", {
            {"show_status_window", true},
            {"minimize_to_tray", true},
            {"notifications_enabled", true},
            {"start_with_system", false}
        }},
        {"privacy", {
            {"store_metrics", false},
            {"metrics_retention_days", 30}
        }}
    };
}

nlohmann::json* Config::GetNestedValue(const std::string& key, bool create) {
    std::vector<std::string> path_parts;
    std::stringstream ss(key);
    std::string part;
    
    while (std::getline(ss, part, '.')) {
        if (!part.empty()) {
            path_parts.push_back(part);
        }
    }
    
    if (path_parts.empty()) {
        return nullptr;
    }
    
    nlohmann::json* current = &s_config;
    
    for (size_t i = 0; i < path_parts.size(); ++i) {
        const auto& key_part = path_parts[i];
        
        if (i == path_parts.size() - 1) {
            // Last part - return reference to the value
            if (create && !current->contains(key_part)) {
                (*current)[key_part] = nullptr;
            }
            
            if (current->contains(key_part)) {
                return &(*current)[key_part];
            }
            return nullptr;
        }
        
        // Intermediate part - ensure it's an object
        if (!current->contains(key_part)) {
            if (create) {
                (*current)[key_part] = nlohmann::json::object();
            } else {
                return nullptr;
            }
        }
        
        if (!(*current)[key_part].is_object()) {
            return nullptr;  // Path blocked by non-object value
        }
        
        current = &(*current)[key_part];
    }
    
    return current;
}

} // namespace eyehealth::infra
