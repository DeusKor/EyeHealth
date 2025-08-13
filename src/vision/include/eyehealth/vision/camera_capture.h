/**
 * @file camera_capture.h  
 * @brief Interface for camera capture abstraction
 */

#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <cstdint>

namespace eyehealth::vision {

/**
 * @brief Represents a single camera frame
 */
struct Frame {
    std::vector<uint8_t> data;     ///< Image data (RGB or grayscale)
    int width{0};                  ///< Frame width in pixels
    int height{0};                 ///< Frame height in pixels  
    int channels{3};               ///< Number of channels (1=grayscale, 3=RGB)
    uint64_t timestamp_ms{0};      ///< Frame timestamp in milliseconds
    
    bool IsValid() const noexcept {
        return !data.empty() && width > 0 && height > 0 && channels > 0;
    }
    
    size_t ExpectedDataSize() const noexcept {
        return static_cast<size_t>(width * height * channels);
    }
};

/**
 * @brief Camera device information
 */
struct CameraInfo {
    int index{-1};                 ///< Camera device index
    std::string name;              ///< Human-readable camera name
    int max_width{640};            ///< Maximum supported width
    int max_height{480};           ///< Maximum supported height
    bool available{false};         ///< Whether camera is currently available
};

/**
 * @brief Camera capture interface for abstracting camera access
 * 
 * Provides async frame capture with configurable FPS and resolution.
 * All implementations must be thread-safe for Start/Stop operations.
 */
class ICameraCapture {
public:
    virtual ~ICameraCapture() = default;
    
    /**
     * @brief Callback function type for frame delivery
     * @param frame The captured frame (may be invalid on error)
     */
    using FrameCallback = std::function<void(const Frame& frame)>;
    
    /**
     * @brief Get list of available cameras
     * @return Vector of camera information
     */
    virtual std::vector<CameraInfo> GetAvailableCameras() = 0;
    
    /**
     * @brief Start camera capture
     * @param camera_index Index of camera to use
     * @param callback Function to call for each frame
     * @param target_fps Desired frames per second (0 = max rate)
     * @param width Desired frame width (0 = camera default)
     * @param height Desired frame height (0 = camera default)
     * @return True on success, false on failure
     */
    virtual bool Start(int camera_index, 
                      FrameCallback callback,
                      int target_fps = 30,
                      int width = 0, 
                      int height = 0) = 0;
    
    /**
     * @brief Stop camera capture
     * @note Must be safe to call multiple times
     */
    virtual void Stop() = 0;
    
    /**
     * @brief Check if camera is currently capturing
     * @return True if capturing frames
     */
    virtual bool IsCapturing() const = 0;
    
    /**
     * @brief Get current frame rate (actual, not target)
     * @return Frames per second, or 0 if not capturing
     */
    virtual double GetActualFPS() const = 0;
    
    /**
     * @brief Get last error message
     * @return Error description, or empty if no error
     */
    virtual std::string GetLastError() const = 0;
};

} // namespace eyehealth::vision
