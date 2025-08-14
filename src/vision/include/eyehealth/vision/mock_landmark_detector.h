/**
 * @file mock_landmark_detector.h
 * @brief Mock implementation of facial landmark detection for testing
 */

#pragma once

#include "eyehealth/vision/landmark_detector.h"
#include <random>

namespace eyehealth::vision {

/**
 * @brief Mock landmark detector for testing and development
 * 
 * Generates realistic but synthetic facial landmarks that can be used
 * to test EAR calculation and blink analysis without requiring a camera
 * or OpenCV. Useful for unit tests and development.
 */
class MockLandmarkDetector : public ILandmarkDetector {
public:
    /**
     * @brief Mock detection configuration
     */
    struct MockConfig {
        bool simulate_blinks = true;         ///< Simulate realistic blink patterns
        double blink_frequency_hz = 0.3;     ///< Average blinks per second
        double baseline_ear = 0.25;          ///< Baseline EAR when eyes are open
        double closed_ear = 0.05;            ///< EAR when eyes are fully closed
        double noise_level = 0.01;           ///< Random noise to add to EAR
        uint64_t blink_duration_ms = 150;    ///< Average blink duration
    };

    explicit MockLandmarkDetector(const MockConfig& config = {});
    
    // ILandmarkDetector interface
    bool Initialize() override;
    void Shutdown() override;
    
#ifdef HAVE_OPENCV
    bool DetectLandmarks(const cv::Mat& frame, FacialLandmarks& landmarks) override;
#else
    bool DetectLandmarks(const void* frame, FacialLandmarks& landmarks) override;
#endif
    
    bool IsInitialized() const override;
    
    /**
     * @brief Update mock configuration
     */
    void UpdateConfig(const MockConfig& config);
    
    /**
     * @brief Simulate specific eye state for testing
     */
    void SimulateEyeState(double left_ear, double right_ear);
    
    /**
     * @brief Reset to automatic simulation mode
     */
    void ResetToAutoMode();

private:
    MockConfig config_;
    std::mt19937 rng_;
    std::uniform_real_distribution<double> noise_dist_;
    std::uniform_real_distribution<double> uniform_dist_;
    
    uint64_t last_blink_time_ms_ = 0;
    uint64_t blink_start_time_ms_ = 0;
    bool in_blink_ = false;
    bool initialized_ = false;
    
    // Manual control state
    bool manual_mode_ = false;
    double manual_left_ear_ = 0.25;
    double manual_right_ear_ = 0.25;
    
    /**
     * @brief Get current timestamp in milliseconds
     */
    uint64_t GetCurrentTimeMs() const;
    
#ifdef HAVE_OPENCV
    /**
     * @brief Generate realistic landmark points around the eyes
     */
    void GenerateEyeLandmarks(FacialLandmarks& landmarks, double left_ear, double right_ear);
#endif
};

} // namespace eyehealth::vision
