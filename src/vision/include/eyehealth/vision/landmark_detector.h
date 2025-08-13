/**
 * @file landmark_detector.h
 * @brief Interface for facial landmark detection
 */

#pragma once

#include "camera_capture.h"
#include <array>
#include <optional>
#include <cmath>

namespace eyehealth::vision {

/**
 * @brief 2D point with floating-point coordinates
 */
struct Point2f {
    float x{0.0f};
    float y{0.0f};
    
    Point2f() = default;
    Point2f(float x_, float y_) : x(x_), y(y_) {}
    
    // Distance to another point
    float DistanceTo(const Point2f& other) const {
        const float dx = x - other.x;
        const float dy = y - other.y;
        return std::sqrt(dx * dx + dy * dy);
    }
};

/**
 * @brief Eye landmarks - 6 points per eye for EAR calculation
 * 
 * Points are ordered as:
 * 0: Left corner  
 * 1: Top-left
 * 2: Top-right  
 * 3: Right corner
 * 4: Bottom-right
 * 5: Bottom-left
 */
using EyeLandmarks = std::array<Point2f, 6>;

/**
 * @brief Face detection result with eye landmarks
 */
struct FaceDetection {
    EyeLandmarks left_eye;         ///< Left eye 6-point landmarks
    EyeLandmarks right_eye;        ///< Right eye 6-point landmarks
    float confidence{0.0f};        ///< Detection confidence [0.0-1.0]
    bool valid{false};             ///< Whether detection is valid
    
    Point2f face_center{0.0f, 0.0f}; ///< Approximate face center
    float face_size{0.0f};         ///< Approximate face size in pixels
};

/**
 * @brief Interface for facial landmark detection
 * 
 * Detects faces in camera frames and extracts eye landmarks
 * for Eye Aspect Ratio (EAR) calculation.
 */
class ILandmarkDetector {
public:
    virtual ~ILandmarkDetector() = default;
    
    /**
     * @brief Initialize the detector with model parameters
     * @param model_path Path to detection model (empty = default)
     * @param min_face_size Minimum face size in pixels
     * @param confidence_threshold Minimum confidence for valid detection
     * @return True on successful initialization
     */
    virtual bool Initialize(const std::string& model_path = "",
                           int min_face_size = 100,
                           float confidence_threshold = 0.7f) = 0;
    
    /**
     * @brief Detect face landmarks in a frame
     * @param frame Input camera frame  
     * @return Face detection result (may be invalid)
     */
    virtual FaceDetection DetectLandmarks(const Frame& frame) = 0;
    
    /**
     * @brief Check if detector is ready for use
     * @return True if initialized and ready
     */
    virtual bool IsInitialized() const = 0;
    
    /**
     * @brief Get detector performance statistics
     * @return Average detection time in milliseconds
     */
    virtual double GetAverageDetectionTimeMs() const = 0;
    
    /**
     * @brief Get last error message
     * @return Error description, or empty if no error
     */
    virtual std::string GetLastError() const = 0;
};

} // namespace eyehealth::vision
