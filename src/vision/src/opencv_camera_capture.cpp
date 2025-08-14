#include "eyehealth/vision/opencv_camera_capture.h"

#ifdef HAVE_OPENCV

#include "eyehealth/infra/logging.h"
#include <chrono>

namespace eyehealth::vision {

OpenCVCameraCapture::OpenCVCameraCapture(int camera_index) 
    : camera_index_(camera_index) {
}

OpenCVCameraCapture::~OpenCVCameraCapture() {
    Shutdown();
}

bool OpenCVCameraCapture::Initialize() {
    if (initialized_.load()) {
        return true;
    }

    EH_INFO("Initializing OpenCV camera capture (index: {})", camera_index_);
    
    try {
        capture_.open(camera_index_);
        if (!capture_.isOpened()) {
            EH_ERROR("Failed to open camera with index {}", camera_index_);
            return false;
        }

        // Set reasonable defaults for eye tracking
        capture_.set(cv::CAP_PROP_FRAME_WIDTH, 640);
        capture_.set(cv::CAP_PROP_FRAME_HEIGHT, 480);
        capture_.set(cv::CAP_PROP_FPS, 30);
        
        // Verify the camera is working by capturing a test frame
        cv::Mat test_frame;
        if (!capture_.read(test_frame) || test_frame.empty()) {
            EH_ERROR("Failed to capture test frame from camera {}", camera_index_);
            capture_.release();
            return false;
        }

        initialized_.store(true);
        camera_info_cached_ = false; // Force refresh on next info request
        
        EH_INFO("Camera {} initialized successfully ({}x{} @ {}fps)", 
                camera_index_, 
                static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_WIDTH)),
                static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_HEIGHT)),
                static_cast<int>(capture_.get(cv::CAP_PROP_FPS)));
        
        return true;
        
    } catch (const std::exception& e) {
        EH_ERROR("Exception during camera initialization: {}", e.what());
        return false;
    }
}

void OpenCVCameraCapture::Shutdown() {
    if (!initialized_.load()) {
        return;
    }

    EH_INFO("Shutting down camera capture");
    
    StopCapture();
    
    if (capture_.isOpened()) {
        capture_.release();
    }
    
    initialized_.store(false);
    camera_info_cached_ = false;
}

bool OpenCVCameraCapture::IsInitialized() const {
    return initialized_.load();
}

void OpenCVCameraCapture::SetFrameCallback(FrameCallback callback) {
    frame_callback_ = callback;
}

bool OpenCVCameraCapture::StartCapture() {
    if (!initialized_.load()) {
        EH_ERROR("Cannot start capture - camera not initialized");
        return false;
    }
    
    if (capturing_.load()) {
        EH_WARN("Camera capture already running");
        return true;
    }
    
    if (!frame_callback_) {
        EH_ERROR("Cannot start capture - no frame callback set");
        return false;
    }

    EH_INFO("Starting camera capture");
    
    should_stop_.store(false);
    capturing_.store(true);
    frames_captured_.store(0);
    frames_dropped_.store(0);
    start_time_ = std::chrono::steady_clock::now();
    
    capture_thread_ = std::thread(&OpenCVCameraCapture::CaptureLoop, this);
    
    return true;
}

void OpenCVCameraCapture::StopCapture() {
    if (!capturing_.load()) {
        return;
    }

    EH_INFO("Stopping camera capture");
    
    should_stop_.store(true);
    capturing_.store(false);
    
    if (capture_thread_.joinable()) {
        capture_thread_.join();
    }
    
    // Log capture statistics
    auto duration = std::chrono::steady_clock::now() - start_time_;
    auto duration_sec = std::chrono::duration_cast<std::chrono::seconds>(duration).count();
    
    if (duration_sec > 0) {
        auto fps = frames_captured_.load() / static_cast<double>(duration_sec);
        EH_INFO("Capture session stats: {} frames in {}s ({:.1f} fps, {} dropped)",
                frames_captured_.load(), duration_sec, fps, frames_dropped_.load());
    }
}

bool OpenCVCameraCapture::IsCapturing() const {
    return capturing_.load();
}

ICameraCapture::CameraInfo OpenCVCameraCapture::GetCameraInfo() const {
    if (!initialized_.load()) {
        return {};
    }
    
    if (!camera_info_cached_) {
        camera_info_ = {};
        camera_info_.camera_index = camera_index_;
        camera_info_.width = static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_WIDTH));
        camera_info_.height = static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_HEIGHT));
        camera_info_.fps = static_cast<double>(capture_.get(cv::CAP_PROP_FPS));
        camera_info_.is_color = true; // OpenCV typically provides color frames
        
        // Get backend info if available
        int backend = static_cast<int>(capture_.get(cv::CAP_PROP_BACKEND));
        camera_info_.backend_name = cv::videoio_registry::getBackendName(static_cast<cv::VideoCaptureAPIs>(backend));
        
        camera_info_cached_ = true;
    }
    
    return camera_info_;
}

bool OpenCVCameraCapture::SetProperty(CameraProperty property, double value) {
    if (!initialized_.load()) {
        return false;
    }
    
    int cv_property;
    switch (property) {
        case CameraProperty::WIDTH:
            cv_property = cv::CAP_PROP_FRAME_WIDTH;
            break;
        case CameraProperty::HEIGHT:
            cv_property = cv::CAP_PROP_FRAME_HEIGHT;
            break;
        case CameraProperty::FPS:
            cv_property = cv::CAP_PROP_FPS;
            break;
        case CameraProperty::BRIGHTNESS:
            cv_property = cv::CAP_PROP_BRIGHTNESS;
            break;
        case CameraProperty::CONTRAST:
            cv_property = cv::CAP_PROP_CONTRAST;
            break;
        case CameraProperty::EXPOSURE:
            cv_property = cv::CAP_PROP_EXPOSURE;
            break;
        default:
            EH_WARN("Unsupported camera property: {}", static_cast<int>(property));
            return false;
    }
    
    bool success = capture_.set(cv_property, value);
    if (success) {
        camera_info_cached_ = false; // Force refresh
        EH_DEBUG("Set camera property {} to {}", static_cast<int>(property), value);
    } else {
        EH_WARN("Failed to set camera property {} to {}", static_cast<int>(property), value);
    }
    
    return success;
}

double OpenCVCameraCapture::GetProperty(CameraProperty property) const {
    if (!initialized_.load()) {
        return -1.0;
    }
    
    int cv_property;
    switch (property) {
        case CameraProperty::WIDTH:
            cv_property = cv::CAP_PROP_FRAME_WIDTH;
            break;
        case CameraProperty::HEIGHT:
            cv_property = cv::CAP_PROP_FRAME_HEIGHT;
            break;
        case CameraProperty::FPS:
            cv_property = cv::CAP_PROP_FPS;
            break;
        case CameraProperty::BRIGHTNESS:
            cv_property = cv::CAP_PROP_BRIGHTNESS;
            break;
        case CameraProperty::CONTRAST:
            cv_property = cv::CAP_PROP_CONTRAST;
            break;
        case CameraProperty::EXPOSURE:
            cv_property = cv::CAP_PROP_EXPOSURE;
            break;
        default:
            return -1.0;
    }
    
    return capture_.get(cv_property);
}

void OpenCVCameraCapture::CaptureLoop() {
    EH_DEBUG("Camera capture thread started");
    
    cv::Mat frame;
    auto last_frame_time = std::chrono::steady_clock::now();
    
    while (!should_stop_.load()) {
        try {
            // Capture frame with timeout
            if (!capture_.read(frame)) {
                EH_WARN("Failed to capture frame from camera {}", camera_index_);
                frames_dropped_.fetch_add(1);
                std::this_thread::sleep_for(std::chrono::milliseconds(33)); // ~30fps fallback
                continue;
            }
            
            if (frame.empty()) {
                EH_WARN("Captured empty frame from camera {}", camera_index_);
                frames_dropped_.fetch_add(1);
                continue;
            }
            
            frames_captured_.fetch_add(1);
            
            // Create frame data
            FrameData frame_data;
            frame_data.data = frame.data;
            frame_data.width = frame.cols;
            frame_data.height = frame.rows;
            frame_data.channels = frame.channels();
            frame_data.timestamp_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now().time_since_epoch()
            ).count();
            
            // Calculate frame timing
            auto now = std::chrono::steady_clock::now();
            frame_data.frame_interval_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                now - last_frame_time
            ).count();
            last_frame_time = now;
            
            // Deliver frame to callback
            if (frame_callback_) {
                frame_callback_(frame_data);
            }
            
        } catch (const std::exception& e) {
            EH_ERROR("Exception in capture loop: {}", e.what());
            frames_dropped_.fetch_add(1);
        }
        
        // Small yield to prevent excessive CPU usage
        std::this_thread::yield();
    }
    
    EH_DEBUG("Camera capture thread stopped");
}

} // namespace eyehealth::vision

#endif // HAVE_OPENCV
