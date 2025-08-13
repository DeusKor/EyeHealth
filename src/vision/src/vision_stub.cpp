#include "eyehealth/vision/ear_calculator.h"
#include <atomic>
#include <cmath>

namespace eyehealth::vision {

EARResult EarCalculator::CalculateEAR(const FaceDetection& detection, uint64_t timestamp_ms) {
    EARResult result;
    result.timestamp_ms = timestamp_ms;
    
    if (!detection.valid) {
        return result; // valid = false by default
    }
    
    // Calculate individual eye EARs
    result.left_ear = CalculateSingleEyeEAR(detection.left_eye);
    result.right_ear = CalculateSingleEyeEAR(detection.right_eye);
    
    // Check if both eyes have valid EAR
    if (result.left_ear >= 0.0f && result.right_ear >= 0.0f) {
        result.combined_ear = (result.left_ear + result.right_ear) / 2.0f;
        result.valid = true;
        calculation_count_.fetch_add(1, std::memory_order_relaxed);
    }
    
    return result;
}

float EarCalculator::CalculateSingleEyeEAR(const EyeLandmarks& eye_landmarks) {
    if (!IsValidEyeLandmarks(eye_landmarks)) {
        return -1.0f;
    }
    
    // EAR formula: (||p2-p6|| + ||p3-p5||) / (2 * ||p1-p4||)
    // Points: 0=left_corner, 1=top_left, 2=top_right, 3=right_corner, 4=bottom_right, 5=bottom_left
    
    const float vertical_1 = EuclideanDistance(eye_landmarks[1], eye_landmarks[5]); // top_left to bottom_left
    const float vertical_2 = EuclideanDistance(eye_landmarks[2], eye_landmarks[4]); // top_right to bottom_right  
    const float horizontal = EuclideanDistance(eye_landmarks[0], eye_landmarks[3]); // left_corner to right_corner
    
    // Avoid division by zero
    if (horizontal < 1e-6f) {
        return -1.0f;
    }
    
    const float ear = (vertical_1 + vertical_2) / (2.0f * horizontal);
    
    // Sanity check: EAR should be between 0 and 1 for reasonable eye shapes
    if (ear < 0.0f || ear > 1.0f) {
        return -1.0f;
    }
    
    return ear;
}

size_t EarCalculator::GetCalculationCount() const {
    return calculation_count_.load(std::memory_order_relaxed);
}

void EarCalculator::ResetStatistics() {
    calculation_count_.store(0, std::memory_order_relaxed);
}

bool EarCalculator::IsValidEyeLandmarks(const EyeLandmarks& landmarks) const {
    // Check that all points are reasonable (not all zeros, not extreme values)
    for (const auto& point : landmarks) {
        if (point.x < -1000.0f || point.x > 10000.0f || 
            point.y < -1000.0f || point.y > 10000.0f) {
            return false;
        }
    }
    
    // Check that landmarks form a reasonable eye shape (some minimum spread)
    const float min_width = EuclideanDistance(landmarks[0], landmarks[3]); // horizontal span
    const float min_height = std::max(
        EuclideanDistance(landmarks[1], landmarks[5]),  // left vertical
        EuclideanDistance(landmarks[2], landmarks[4])   // right vertical
    );
    
    return min_width >= 5.0f && min_height >= 1.0f; // Minimum reasonable eye dimensions
}

float EarCalculator::EuclideanDistance(const Point2f& p1, const Point2f& p2) const {
    const float dx = p1.x - p2.x;
    const float dy = p1.y - p2.y;
    return std::sqrt(dx * dx + dy * dy);
}

} // namespace eyehealth::vision
