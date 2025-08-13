/**
 * @file ear_calculator.h
 * @brief Eye Aspect Ratio (EAR) calculation for blink detection
 */

#pragma once

#include "landmark_detector.h"
#include <atomic>

namespace eyehealth::vision {

/**
 * @brief Eye Aspect Ratio calculation result
 */
struct EARResult {
    float left_ear{0.0f};          ///< Left eye aspect ratio
    float right_ear{0.0f};         ///< Right eye aspect ratio  
    float combined_ear{0.0f};      ///< Combined/average EAR
    bool valid{false};             ///< Whether calculation is valid
    uint64_t timestamp_ms{0};      ///< Calculation timestamp
};

/**
 * @brief Interface for Eye Aspect Ratio calculation
 * 
 * Calculates EAR from 6-point eye landmarks using the formula:
 * EAR = (||p2-p6|| + ||p3-p5||) / (2 * ||p1-p4||)
 * 
 * Where p1-p6 are the 6 landmark points around the eye.
 * Higher EAR = more open eye, Lower EAR = more closed eye.
 */
class IEarCalculator {
public:
    virtual ~IEarCalculator() = default;
    
    /**
     * @brief Calculate EAR from face detection landmarks
     * @param detection Face detection with eye landmarks
     * @param timestamp_ms Timestamp for the calculation
     * @return EAR calculation result
     */
    virtual EARResult CalculateEAR(const FaceDetection& detection,
                                  uint64_t timestamp_ms) = 0;
    
    /**
     * @brief Calculate EAR for a single eye  
     * @param eye_landmarks 6-point eye landmarks
     * @return EAR value, or -1.0 if invalid
     */
    virtual float CalculateSingleEyeEAR(const EyeLandmarks& eye_landmarks) = 0;
    
    /**
     * @brief Get statistics about EAR calculations
     * @return Number of valid calculations performed
     */
    virtual size_t GetCalculationCount() const = 0;
    
    /**
     * @brief Reset calculation statistics
     */
    virtual void ResetStatistics() = 0;
};

/**
 * @brief Standard implementation of EAR calculation
 * 
 * Uses the standard EAR formula from facial landmark literature.
 * Thread-safe for concurrent calculations.
 */
class EarCalculator : public IEarCalculator {
public:
    EarCalculator() = default;
    
    EARResult CalculateEAR(const FaceDetection& detection,
                          uint64_t timestamp_ms) override;
    
    float CalculateSingleEyeEAR(const EyeLandmarks& eye_landmarks) override;
    
    size_t GetCalculationCount() const override;
    void ResetStatistics() override;

private:
    mutable std::atomic<size_t> calculation_count_{0};
    
    bool IsValidEyeLandmarks(const EyeLandmarks& landmarks) const;
    float EuclideanDistance(const Point2f& p1, const Point2f& p2) const;
};

} // namespace eyehealth::vision
