/**
 * @file main.cpp
 * @brief Entry point for EyeHealth desktop application
 */

#include "eyehealth/infra/logging.h"
#include "eyehealth/infra/config.h"
#include "eyehealth/infra/event_bus.h"
#include <iostream>
#include <filesystem>
#include <cstdlib>
#include <chrono>

using namespace eyehealth::infra;

int main(int argc, char* argv[]) {
    try {
        // Initialize logging
        Logger::Initialize(spdlog::level::info, "eyehealth.log");
        EH_INFO("EyeHealth application starting...");
        
        // Load configuration
        const auto config_path = std::filesystem::path("config") / "eyehealth.json";
        if (!Config::Load(config_path)) {
            EH_ERROR("Failed to load configuration: {}", Config::GetLastError());
            return EXIT_FAILURE;
        }
        
        EH_INFO("Configuration loaded from: {}", config_path.string());
        
        // Test configuration system
        const int camera_index = Config::Get<int>("vision.camera_index", 0);
        const bool notifications = Config::Get<bool>("ui.notifications_enabled", true);
        
        EH_INFO("Camera index: {}", camera_index);
        EH_INFO("Notifications enabled: {}", notifications);
        
        // Test event bus with a simple event
        struct TestEvent {
            std::string message;
            int value;
        };
        
        // Subscribe to test events
        auto subscription = EventBus::Subscribe<TestEvent>([](const TestEvent& event) {
            EH_INFO("Received event: {} (value: {})", event.message, event.value);
        });
        
        // Publish a test event
        EventBus::Publish<TestEvent>({"Hello from Phase 0!", 42});
        
        EH_INFO("Phase 0 - Bootstrap complete! All systems operational.");
        EH_INFO("Event subscriptions: {}", EventBus::GetSubscriptionCount<TestEvent>());
        
        // Save configuration to test persistence
        Config::Set("last_run", std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
        
        if (!Config::Save()) {
            EH_WARN("Failed to save configuration: {}", Config::GetLastError());
        }
        
        EH_INFO("Application completed successfully");
        Logger::Shutdown();
        
        return EXIT_SUCCESS;
        
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        Logger::Shutdown();
        return EXIT_FAILURE;
    }
}
