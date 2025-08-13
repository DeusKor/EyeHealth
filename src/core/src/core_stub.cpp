#include "eyehealth/core/blink_analyzer.h"
#include <mutex>
#include <algorithm>
#include <chrono>

namespace eyehealth::core {

BlinkAnalyzer::BlinkAnalyzer(BlinkAnalysisConfig config) 
    : config_(config), analysis_start_timestamp_(GetCurrentTimeMs()) {
}

void BlinkAnalyzer::ProcessEAR(const eyehealth::vision::EARResult& ear_result) {
    if (!ear_result.valid) {
        return;
    }
    
    last_ear_timestamp_ = ear_result.timestamp_ms;
    last_ear_value_ = ear_result.combined_ear;
    
    // Update running statistics
    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_.total_analysis_time_ms = ear_result.timestamp_ms - analysis_start_timestamp_;
        
        // Running average EAR (simple exponential moving average)
        const float alpha = 0.1f; // Smoothing factor
        if (stats_.average_ear == 0.0f) {
            stats_.average_ear = ear_result.combined_ear;
        } else {
            stats_.average_ear = alpha * ear_result.combined_ear + (1.0f - alpha) * stats_.average_ear;
        }
    }
    
    UpdateEyeState(ear_result.combined_ear, ear_result.timestamp_ms);
}

void BlinkAnalyzer::SetBlinkCallback(BlinkCallback callback) {
    blink_callback_ = callback;
}

void BlinkAnalyzer::SetSluggishEyeCallback(SluggishEyeCallback callback) {
    sluggish_callback_ = callback;
}

BlinkAnalyzer::Statistics BlinkAnalyzer::GetStatistics() const {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    return stats_;
}

void BlinkAnalyzer::ResetStatistics() {
    std::lock_guard<std::mutex> lock(stats_mutex_);
    stats_ = Statistics{};
    analysis_start_timestamp_ = GetCurrentTimeMs();
}

BlinkAnalyzer::EyeState BlinkAnalyzer::GetCurrentEyeState() const {
    return current_state_;
}

uint64_t BlinkAnalyzer::GetTimeSinceLastBlinkMs() const {
    if (last_blink_timestamp_ == 0) {
        return 0; // No blinks recorded yet
    }
    return GetCurrentTimeMs() - last_blink_timestamp_;
}

void BlinkAnalyzer::UpdateConfig(const BlinkAnalysisConfig& new_config) {
    config_ = new_config;
}

void BlinkAnalyzer::UpdateEyeState(float ear, uint64_t timestamp_ms) {
    EyeState proposed_state = current_state_;
    
    // Determine proposed state based on EAR thresholds
    if (ear <= config_.ear_threshold) {
        // Eye appears closed
        if (current_state_ == EyeState::OPEN || current_state_ == EyeState::OPENING) {
            proposed_state = EyeState::CLOSING;
        } else if (current_state_ == EyeState::CLOSING) {
            // Check if we've been closing long enough to be considered closed
            if (timestamp_ms - state_change_timestamp_ >= config_.debounce_time_ms) {
                proposed_state = EyeState::CLOSED;
            }
        } else {
            proposed_state = EyeState::CLOSED;
        }
    } else if (ear >= config_.ear_open_threshold) {
        // Eye appears open
        if (current_state_ == EyeState::CLOSED || current_state_ == EyeState::CLOSING || 
            current_state_ == EyeState::SLUGGISH) {
            proposed_state = EyeState::OPENING;
        } else if (current_state_ == EyeState::OPENING) {
            // Check if we've been opening long enough to be considered open
            if (timestamp_ms - state_change_timestamp_ >= config_.debounce_time_ms) {
                proposed_state = EyeState::OPEN;
            }
        } else {
            proposed_state = EyeState::OPEN;
        }
    }
    
    // Check for sluggish eye condition
    if ((current_state_ == EyeState::CLOSED || proposed_state == EyeState::CLOSED) &&
        eye_closed_start_timestamp_ > 0) {
        uint64_t closed_duration = timestamp_ms - eye_closed_start_timestamp_;
        if (closed_duration >= config_.sluggish_threshold_ms) {
            proposed_state = EyeState::SLUGGISH;
        }
    }
    
    // Apply state transition if valid
    if (ShouldChangeState(proposed_state, ear, timestamp_ms)) {
        ProcessStateTransition(proposed_state, timestamp_ms, ear);
    }
}

void BlinkAnalyzer::ProcessStateTransition(EyeState new_state, uint64_t timestamp_ms, float ear) {
    EyeState old_state = current_state_;
    current_state_ = new_state;
    state_change_timestamp_ = timestamp_ms;
    
    // Handle specific transitions
    switch (new_state) {
        case EyeState::CLOSED:
            if (old_state == EyeState::CLOSING) {
                eye_closed_start_timestamp_ = timestamp_ms;
            }
            break;
            
        case EyeState::OPEN:
            if (old_state == EyeState::OPENING || old_state == EyeState::CLOSED || old_state == EyeState::SLUGGISH) {
                // Completed a blink cycle
                if (eye_closed_start_timestamp_ > 0) {
                    uint32_t blink_duration = static_cast<uint32_t>(timestamp_ms - eye_closed_start_timestamp_);
                    EmitBlinkEvent(timestamp_ms, ear, blink_duration);
                    eye_closed_start_timestamp_ = 0;
                }
                
                // End sluggish state if active
                if (in_sluggish_state_) {
                    EmitSluggishEvent(SluggishEyeEvent::Type::ENDED, timestamp_ms);
                    in_sluggish_state_ = false;
                }
            }
            break;
            
        case EyeState::SLUGGISH:
            if (!in_sluggish_state_) {
                EmitSluggishEvent(SluggishEyeEvent::Type::STARTED, timestamp_ms);
                in_sluggish_state_ = true;
                sluggish_start_timestamp_ = timestamp_ms;
                min_ear_during_sluggish_ = ear;
            } else {
                // Update minimum EAR during sluggish period
                min_ear_during_sluggish_ = std::min(min_ear_during_sluggish_, ear);
                
                // Emit ongoing event periodically
                uint64_t sluggish_duration = timestamp_ms - sluggish_start_timestamp_;
                if (sluggish_duration % 1000 == 0) { // Every second
                    EmitSluggishEvent(SluggishEyeEvent::Type::ONGOING, timestamp_ms);
                }
            }
            break;
            
        default:
            break;
    }
}

void BlinkAnalyzer::EmitBlinkEvent(uint64_t timestamp_ms, float ear, uint32_t duration_ms) {
    if (!blink_callback_) return;
    
    BlinkEvent event;
    event.timestamp_ms = timestamp_ms;
    event.ear_at_blink = ear;
    event.duration_ms = duration_ms;
    
    // Classify blink type
    if (duration_ms < config_.min_blink_duration_ms) {
        event.type = BlinkEvent::INCOMPLETE;
    } else if (duration_ms > config_.max_blink_duration_ms) {
        event.type = BlinkEvent::SLOW;
    } else {
        event.type = BlinkEvent::NORMAL;
    }
    
    // Update statistics
    {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_.total_blinks++;
        switch (event.type) {
            case BlinkEvent::NORMAL: stats_.normal_blinks++; break;
            case BlinkEvent::SLOW: stats_.slow_blinks++; break;
            case BlinkEvent::INCOMPLETE: stats_.incomplete_blinks++; break;
        }
    }
    
    last_blink_timestamp_ = timestamp_ms;
    blink_callback_(event);
}

void BlinkAnalyzer::EmitSluggishEvent(SluggishEyeEvent::Type type, uint64_t timestamp_ms) {
    if (!sluggish_callback_) return;
    
    SluggishEyeEvent event;
    event.start_timestamp_ms = sluggish_start_timestamp_;
    event.end_timestamp_ms = (type == SluggishEyeEvent::Type::ENDED) ? timestamp_ms : 0;
    event.min_ear_during_event = min_ear_during_sluggish_;
    event.duration_ms = static_cast<uint32_t>(timestamp_ms - sluggish_start_timestamp_);
    event.type = type;
    
    if (type == SluggishEyeEvent::Type::STARTED) {
        std::lock_guard<std::mutex> lock(stats_mutex_);
        stats_.sluggish_events++;
    }
    
    sluggish_callback_(event);
}

bool BlinkAnalyzer::ShouldChangeState(EyeState proposed_state, float ear, uint64_t timestamp_ms) const {
    if (proposed_state == current_state_) {
        return false; // No change needed
    }
    
    // Always allow transition to SLUGGISH (safety priority)
    if (proposed_state == EyeState::SLUGGISH) {
        return true;
    }
    
    // Debounce rapid state changes
    uint64_t time_since_last_change = timestamp_ms - state_change_timestamp_;
    if (time_since_last_change < config_.debounce_time_ms) {
        return false; // Too soon to change state
    }
    
    return true;
}

uint64_t BlinkAnalyzer::GetCurrentTimeMs() const {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

} // namespace eyehealth::core
