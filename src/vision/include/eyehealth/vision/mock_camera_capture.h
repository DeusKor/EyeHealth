/**
 * @file mock_camera_capture.h
 * @brief Mock implementation of camera capture for testing
 */

#pragma once

#include "eyehealth/vision/interfaces/camera_capture.h"
#include <atomic>
#include <thread>
#include <chrono>

namespace eyehealth::vision {

/**
 * @brief Mock camera capture for testing and development
 * 
 * Simulates camera capture without requiring actual hardware.
 * Generates blank frames at a specified frame rate for testing
 * the camera capture interface and integration.
 */
class MockCameraCapture : public ICameraCapture {
public:
    /**
     * @brief Mock camera configuration
     */
    struct MockConfig {
        int width = 640;              ///< Frame width
        int height = 480;             ///< Frame height  
        double fps = 30.0;            ///< Frames per second
        bool simulate_failures = false; ///< Simulate occasional capture failures
    };

    explicit MockCameraCapture(int camera_index = 0, const MockConfig& config = {});
    ~MockCameraCapture();
    
    // ICameraCapture interface
    bool Initialize() override;
    void Shutdown() override;
    bool IsInitialized() const override;
    bool StartCapture(FrameCallback callback) override;
    void StopCapture() override;
    bool IsCapturing() const override;
    CameraStats GetStats() const override;

    /**
     * @brief Update mock configuration
     */
    void UpdateConfig(const MockConfig& config);

private:
    int camera_index_;
    MockConfig config_;
    std::atomic<bool> initialized_{false};
    std::atomic<bool> capturing_{false};
    std::atomic<bool> stop_requested_{false};
    
    std::thread capture_thread_;
    FrameCallback frame_callback_;
    
    // Statistics
    mutable std::mutex stats_mutex_;
    CameraStats stats_;
    
    /**
     * @brief Capture loop that runs in separate thread
     */
    void CaptureLoop();
    
    /**
     * @brief Create a mock frame (simple black image)
     */
    cv::Mat CreateMockFrame();
    
    /**
     * @brief Update capture statistics
     */
    void UpdateStats(bool success);
};

} // namespace eyehealth::vision
