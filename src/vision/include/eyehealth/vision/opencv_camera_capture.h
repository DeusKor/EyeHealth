/**
 * @file opencv_camera_capture.h
 * @brief OpenCV implementation of ICameraCapture interface
 */

#pragma once

#include "eyehealth/vision/camera_capture.h"
#include "eyehealth/infra/build_config.h"

#ifdef HAVE_OPENCV
#include <opencv2/opencv.hpp>
#include <thread>
#include <atomic>
#include <chrono>

namespace eyehealth::vision {

/**
 * @brief OpenCV implementation of camera capture interface
 */
class OpenCVCameraCapture : public ICameraCapture {
public:
    explicit OpenCVCameraCapture(int camera_index = 0);
    ~OpenCVCameraCapture() override;

    // ICameraCapture interface
    bool Initialize() override;
    void Shutdown() override;
    bool IsInitialized() const override;
    void SetFrameCallback(FrameCallback callback) override;
    bool StartCapture() override;
    void StopCapture() override;
    bool IsCapturing() const override;
    
    CameraInfo GetCameraInfo() const override;
    bool SetProperty(CameraProperty property, double value) override;
    double GetProperty(CameraProperty property) const override;

private:
    void CaptureLoop();
    
    int camera_index_;
    cv::VideoCapture capture_;
    
    std::atomic<bool> initialized_{false};
    std::atomic<bool> capturing_{false};
    std::atomic<bool> should_stop_{false};
    
    FrameCallback frame_callback_;
    std::thread capture_thread_;
    
    // Camera info cache
    mutable CameraInfo camera_info_;
    mutable bool camera_info_cached_{false};
    
    // Performance monitoring
    std::atomic<uint64_t> frames_captured_{0};
    std::atomic<uint64_t> frames_dropped_{0};
    std::chrono::steady_clock::time_point start_time_;
};

} // namespace eyehealth::vision

#endif // HAVE_OPENCV
