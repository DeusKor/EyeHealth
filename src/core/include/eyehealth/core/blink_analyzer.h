/**
 * @file blink_analyzer.h  
 * @brief Analyzes EAR data stream to detect blinks and sluggish eye behavior
 */

#pragma once

#include "eyehealth/vision/ear_calculator.h"
#include <chrono>
#include <functional>
#include <mutex>

namespace eyehealth::core {

/**
 * @brief Blink detection events
 */
struct BlinkEvent {
    uint64_t timestamp_ms;         ///< When the blink occurred
    float ear_at_blink;            ///< EAR value at blink detection
    uint32_t duration_ms;          ///< How long eyes were closed (ms)
    enum Type { NORMAL, SLOW, INCOMPLETE } type; ///< Blink classification
};

/**
 * @brief Sluggish eye detection events  
 */
struct SluggishEyeEvent {
    uint64_t start_timestamp_ms;   ///< When sluggish behavior started
    uint64_t end_timestamp_ms;     ///< When it ended (0 if ongoing)
    float min_ear_during_event;    ///< Lowest EAR during the event
    uint32_t duration_ms;          ///< Duration in milliseconds
    enum Type { STARTED, ONGOING, ENDED } type; ///< Event type
};

/**
 * @brief Configuration for blink analysis
 */
struct BlinkAnalysisConfig {
    float ear_threshold = 0.25f;           ///< EAR below this = closed eye
    uint32_t min_blink_duration_ms = 80;   ///< Minimum time for valid blink
    uint32_t max_blink_duration_ms = 400;  ///< Maximum time for normal blink
    uint32_t sluggish_threshold_ms = 800;  ///< Eyes closed longer = sluggish
    uint32_t max_sluggish_duration_ms = 3000; ///< Max time before emergency alert
    
    // Hysteresis to prevent flickering  
    float ear_open_threshold = 0.28f;      ///< EAR above this = definitely open
    uint32_t debounce_time_ms = 50;        ///< Ignore rapid state changes
};

/**
 * @brief Analyzes EAR stream for blink detection and sluggish eye behavior
 * 
 * Uses hysteresis and temporal filtering to provide robust blink detection
 * with configurable thresholds and debouncing.
 */
class BlinkAnalyzer {
public:
    /**
     * @brief Callback function types for events
     */
    using BlinkCallback = std::function<void(const BlinkEvent&)>;
    using SluggishEyeCallback = std::function<void(const SluggishEyeEvent&)>; 
    
    explicit BlinkAnalyzer(BlinkAnalysisConfig config = {});
    
    /**
     * @brief Process new EAR data point
     * @param ear_result EAR calculation result from vision system
     */
    void ProcessEAR(const eyehealth::vision::EARResult& ear_result);
    
    /**
     * @brief Set callback for blink events  
     * @param callback Function to call when blink is detected
     */
    void SetBlinkCallback(BlinkCallback callback);
    
    /**
     * @brief Set callback for sluggish eye events
     * @param callback Function to call for sluggish eye state changes
     */
    void SetSluggishEyeCallback(SluggishEyeCallback callback);
    
    /**
     * @brief Get current analysis statistics
     */
    struct Statistics {
        uint32_t total_blinks = 0;
        uint32_t normal_blinks = 0;
        uint32_t slow_blinks = 0;
        uint32_t incomplete_blinks = 0;
        uint32_t sluggish_events = 0;
        uint64_t total_analysis_time_ms = 0;
        float average_ear = 0.0f;
    };
    
    Statistics GetStatistics() const;
    void ResetStatistics();
    
    /**
     * @brief Get current eye state for UI display
     */
    enum class EyeState { OPEN, CLOSING, CLOSED, OPENING, SLUGGISH, UNKNOWN };
    EyeState GetCurrentEyeState() const;
    
    /**
     * @brief Get time since last blink in milliseconds
     */
    uint64_t GetTimeSinceLastBlinkMs() const;
    
    /**
     * @brief Update configuration while running
     */
    void UpdateConfig(const BlinkAnalysisConfig& new_config);

private:
    BlinkAnalysisConfig config_;
    
    // State tracking
    EyeState current_state_ = EyeState::UNKNOWN;
    uint64_t state_change_timestamp_ = 0;
    uint64_t last_blink_timestamp_ = 0;
    uint64_t eye_closed_start_timestamp_ = 0;
    uint64_t last_ear_timestamp_ = 0;
    float last_ear_value_ = 0.0f;
    
    // Sluggish eye tracking
    bool in_sluggish_state_ = false;
    uint64_t sluggish_start_timestamp_ = 0;
    float min_ear_during_sluggish_ = 1.0f;
    
    // Statistics
    mutable std::mutex stats_mutex_;
    Statistics stats_;
    uint64_t analysis_start_timestamp_ = 0;
    
    // Callbacks
    BlinkCallback blink_callback_;
    SluggishEyeCallback sluggish_callback_;
    
    // Internal methods
    void UpdateEyeState(float ear, uint64_t timestamp_ms);
    void ProcessStateTransition(EyeState new_state, uint64_t timestamp_ms, float ear);
    void EmitBlinkEvent(uint64_t timestamp_ms, float ear, uint32_t duration_ms);
    void EmitSluggishEvent(SluggishEyeEvent::Type type, uint64_t timestamp_ms);
    bool ShouldChangeState(EyeState proposed_state, float ear, uint64_t timestamp_ms) const;
    uint64_t GetCurrentTimeMs() const;
};

} // namespace eyehealth::core
