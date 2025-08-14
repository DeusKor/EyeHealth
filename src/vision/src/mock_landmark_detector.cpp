/**
 * @file mock_landmark_detector.cpp
 * @brief Implementation of mock facial landmark detection
 */

#include "eyehealth/vision/mock_landmark_detector.h"
#include "eyehealth/infra/logging.h"
#include <chrono>
#include <cmath>

#ifdef HAVE_OPENCV
#include <opencv2/opencv.hpp>
#endif

namespace eyehealth::vision {

MockLandmarkDetector::MockLandmarkDetector(const MockConfig& config)
    : config_(config)
    , rng_(std::chrono::steady_clock::now().time_since_epoch().count())
    , noise_dist_(-config.noise_level, config.noise_level)
    , uniform_dist_(0.0, 1.0) {
}

bool MockLandmarkDetector::Initialize() {
    EH_INFO("MockLandmarkDetector: Initializing mock landmark detector");
    initialized_ = true;
    last_blink_time_ms_ = GetCurrentTimeMs();
    return true;
}

void MockLandmarkDetector::Shutdown() {
    EH_INFO("MockLandmarkDetector: Shutting down mock landmark detector");
    initialized_ = false;
}

#ifdef HAVE_OPENCV
bool MockLandmarkDetector::DetectLandmarks(const cv::Mat& /*frame*/, FacialLandmarks& landmarks) {
    if (!initialized_) {
        return false;
    }
    
    double left_ear, right_ear;
    
    if (manual_mode_) {
        // Use manually set EAR values
        left_ear = manual_left_ear_;
        right_ear = manual_right_ear_;
    } else {
        // Simulate realistic blink patterns
        const uint64_t current_time = GetCurrentTimeMs();
        
        // Determine if we should be blinking
        if (!in_blink_) {
            // Check if it's time for a new blink
            const uint64_t time_since_last_blink = current_time - last_blink_time_ms_;
            const double expected_interval_ms = 1000.0 / config_.blink_frequency_hz;
            
            if (time_since_last_blink >= expected_interval_ms * 0.5) {
                // Probability increases over time to simulate natural variation
                const double blink_probability = std::min(
                    1.0, 
                    (time_since_last_blink - expected_interval_ms * 0.5) / (expected_interval_ms * 0.5)
                );
                
                if (uniform_dist_(rng_) < blink_probability * 0.1) { // 10% chance per frame when due
                    in_blink_ = true;
                    blink_start_time_ms_ = current_time;
                    EH_TRACE("MockLandmarkDetector: Starting simulated blink");
                }
            }
        } else {
            // Check if blink should end
            const uint64_t blink_duration = current_time - blink_start_time_ms_;
            if (blink_duration >= config_.blink_duration_ms) {
                in_blink_ = false;
                last_blink_time_ms_ = current_time;
                EH_TRACE("MockLandmarkDetector: Ending simulated blink");
            }
        }
        
        // Calculate EAR based on blink state
        if (in_blink_) {
            // Simulate smooth blink transition
            const uint64_t blink_progress = current_time - blink_start_time_ms_;
            const double progress_ratio = static_cast<double>(blink_progress) / config_.blink_duration_ms;
            
            // Use sine wave for smooth blink motion
            const double blink_phase = std::sin(progress_ratio * M_PI);
            left_ear = config_.baseline_ear - (config_.baseline_ear - config_.closed_ear) * blink_phase;
            right_ear = left_ear; // Synchronized blink
        } else {
            // Eyes open - baseline EAR with small variations
            left_ear = config_.baseline_ear;
            right_ear = config_.baseline_ear;
        }
    }
    
    // Add noise to make it realistic
    left_ear += noise_dist_(rng_);
    right_ear += noise_dist_(rng_);
    
    // Ensure EAR values stay within reasonable bounds
    left_ear = std::max(0.0, std::min(1.0, left_ear));
    right_ear = std::max(0.0, std::min(1.0, right_ear));
    
    // Generate landmark points based on EAR values
    GenerateEyeLandmarks(landmarks, left_ear, right_ear);
    
    return true;
}
#else
bool MockLandmarkDetector::DetectLandmarks(const void* /*frame*/, FacialLandmarks& /*landmarks*/) {
    EH_ERROR("MockLandmarkDetector: OpenCV not available - cannot detect landmarks");
    return false;
}
#endif

bool MockLandmarkDetector::IsInitialized() const {
    return initialized_;
}

void MockLandmarkDetector::UpdateConfig(const MockConfig& config) {
    config_ = config;
    noise_dist_ = std::uniform_real_distribution<double>(-config.noise_level, config.noise_level);
    EH_INFO("MockLandmarkDetector: Configuration updated");
}

void MockLandmarkDetector::SimulateEyeState(double left_ear, double right_ear) {
    manual_mode_ = true;
    manual_left_ear_ = std::max(0.0, std::min(1.0, left_ear));
    manual_right_ear_ = std::max(0.0, std::min(1.0, right_ear));
    EH_DEBUG("MockLandmarkDetector: Manual mode - Left EAR: {:.3f}, Right EAR: {:.3f}", 
             manual_left_ear_, manual_right_ear_);
}

void MockLandmarkDetector::ResetToAutoMode() {
    manual_mode_ = false;
    in_blink_ = false;
    last_blink_time_ms_ = GetCurrentTimeMs();
    EH_INFO("MockLandmarkDetector: Reset to automatic simulation mode");
}

uint64_t MockLandmarkDetector::GetCurrentTimeMs() const {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()
    ).count();
}

#ifdef HAVE_OPENCV
void MockLandmarkDetector::GenerateEyeLandmarks(FacialLandmarks& landmarks, double left_ear, double right_ear) {
    // Clear existing landmarks
    landmarks.clear();
    
    // Generate realistic eye landmarks based on EAR values
    // For simplicity, we'll create a basic eye shape and scale the vertical distance
    
    // Left eye landmarks (points 36-41 in dlib 68-point model)
    const cv::Point2f left_eye_center(150, 200);  // Arbitrary screen coordinates
    const double eye_width = 30.0;
    const double base_eye_height = 15.0;
    const double left_eye_height = left_ear * base_eye_height * 4.0; // EAR to height conversion
    
    // Create left eye landmarks
    landmarks.push_back(left_eye_center + cv::Point2f(-eye_width/2, 0));     // Outer corner
    landmarks.push_back(left_eye_center + cv::Point2f(-eye_width/4, -left_eye_height/2)); // Top-left
    landmarks.push_back(left_eye_center + cv::Point2f(0, -left_eye_height/2));            // Top-center
    landmarks.push_back(left_eye_center + cv::Point2f(eye_width/4, -left_eye_height/2));  // Top-right
    landmarks.push_back(left_eye_center + cv::Point2f(eye_width/2, 0));      // Inner corner
    landmarks.push_back(left_eye_center + cv::Point2f(eye_width/4, left_eye_height/2));   // Bottom-right
    landmarks.push_back(left_eye_center + cv::Point2f(0, left_eye_height/2));             // Bottom-center
    landmarks.push_back(left_eye_center + cv::Point2f(-eye_width/4, left_eye_height/2));  // Bottom-left
    
    // Right eye landmarks (points 42-47 in dlib 68-point model)
    const cv::Point2f right_eye_center(250, 200);
    const double right_eye_height = right_ear * base_eye_height * 4.0;
    
    // Create right eye landmarks
    landmarks.push_back(right_eye_center + cv::Point2f(-eye_width/2, 0));     // Inner corner
    landmarks.push_back(right_eye_center + cv::Point2f(-eye_width/4, -right_eye_height/2)); // Top-left
    landmarks.push_back(right_eye_center + cv::Point2f(0, -right_eye_height/2));            // Top-center
    landmarks.push_back(right_eye_center + cv::Point2f(eye_width/4, -right_eye_height/2));  // Top-right
    landmarks.push_back(right_eye_center + cv::Point2f(eye_width/2, 0));      // Outer corner
    landmarks.push_back(right_eye_center + cv::Point2f(eye_width/4, right_eye_height/2));   // Bottom-right
    landmarks.push_back(right_eye_center + cv::Point2f(0, right_eye_height/2));             // Bottom-center
    landmarks.push_back(right_eye_center + cv::Point2f(-eye_width/4, right_eye_height/2));  // Bottom-left
    
    EH_TRACE("MockLandmarkDetector: Generated {} landmarks (Left EAR: {:.3f}, Right EAR: {:.3f})", 
             landmarks.size(), left_ear, right_ear);
}
#endif

} // namespace eyehealth::vision
