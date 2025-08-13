#include <gtest/gtest.h>
#include "eyehealth/vision/ear_calculator.h"
#include <thread>
#include <vector>

using namespace eyehealth::vision;

class EarCalculatorTest : public ::testing::Test {
protected:
    void SetUp() override {
        calculator_ = std::make_unique<EarCalculator>();
    }
    
    // Helper to create symmetric eye landmarks (for testing)
    EyeLandmarks CreateSymmetricEye(float eye_width, float eye_height) {
        EyeLandmarks landmarks;
        float half_width = eye_width / 2.0f;
        float half_height = eye_height / 2.0f;
        
        // Standard eye shape: left_corner, top_left, top_right, right_corner, bottom_right, bottom_left
        landmarks[0] = Point2f(-half_width, 0.0f);      // left corner
        landmarks[1] = Point2f(-half_width * 0.3f, -half_height); // top left
        landmarks[2] = Point2f(half_width * 0.3f, -half_height);  // top right
        landmarks[3] = Point2f(half_width, 0.0f);       // right corner
        landmarks[4] = Point2f(half_width * 0.3f, half_height);   // bottom right
        landmarks[5] = Point2f(-half_width * 0.3f, half_height);  // bottom left
        
        return landmarks;
    }
    
    // Helper to create closed eye (very low EAR)
    EyeLandmarks CreateClosedEye(float eye_width) {
        EyeLandmarks landmarks;
        float half_width = eye_width / 2.0f;
        
        // All vertical points collapsed to nearly the same y-coordinate
        landmarks[0] = Point2f(-half_width, 0.0f);      
        landmarks[1] = Point2f(-half_width * 0.3f, -0.5f); // barely open
        landmarks[2] = Point2f(half_width * 0.3f, -0.5f);  
        landmarks[3] = Point2f(half_width, 0.0f);       
        landmarks[4] = Point2f(half_width * 0.3f, 0.5f);   
        landmarks[5] = Point2f(-half_width * 0.3f, 0.5f);  
        
        return landmarks;
    }
    
    std::unique_ptr<EarCalculator> calculator_;
};

TEST_F(EarCalculatorTest, CalculateEARWithValidDetection) {
    // Create a face detection with reasonable eye landmarks
    FaceDetection detection;
    detection.valid = true;
    detection.left_eye = CreateSymmetricEye(40.0f, 15.0f);  // Reasonable eye proportions
    detection.right_eye = CreateSymmetricEye(40.0f, 15.0f);
    detection.confidence = 0.9f;
    
    EARResult result = calculator_->CalculateEAR(detection, 12345);
    
    EXPECT_TRUE(result.valid);
    EXPECT_GT(result.left_ear, 0.0f);
    EXPECT_GT(result.right_ear, 0.0f);
    EXPECT_GT(result.combined_ear, 0.0f);
    EXPECT_LT(result.combined_ear, 1.0f); // EAR should be reasonable
    EXPECT_EQ(result.timestamp_ms, 12345);
    
    // For symmetric eyes, left and right EAR should be very similar
    EXPECT_NEAR(result.left_ear, result.right_ear, 0.01f);
    EXPECT_NEAR(result.combined_ear, (result.left_ear + result.right_ear) / 2.0f, 0.001f);
}

TEST_F(EarCalculatorTest, InvalidDetectionReturnsInvalidResult) {
    FaceDetection invalid_detection;
    invalid_detection.valid = false;
    
    EARResult result = calculator_->CalculateEAR(invalid_detection, 12345);
    
    EXPECT_FALSE(result.valid);
    EXPECT_EQ(result.timestamp_ms, 12345);
}

TEST_F(EarCalculatorTest, EARFormulaCorrectness) {
    // Test the EAR formula with known landmark positions
    EyeLandmarks landmarks;
    
    // Create a perfect eye shape where we can predict the EAR
    // Eye width = 20, Eye height at two points = 10 each
    landmarks[0] = Point2f(0.0f, 0.0f);    // left corner
    landmarks[1] = Point2f(5.0f, -5.0f);   // top left
    landmarks[2] = Point2f(15.0f, -5.0f);  // top right  
    landmarks[3] = Point2f(20.0f, 0.0f);   // right corner
    landmarks[4] = Point2f(15.0f, 5.0f);   // bottom right
    landmarks[5] = Point2f(5.0f, 5.0f);    // bottom left
    
    // Expected EAR = (10 + 10) / (2 * 20) = 20/40 = 0.5
    float ear = calculator_->CalculateSingleEyeEAR(landmarks);
    
    EXPECT_NEAR(ear, 0.5f, 0.01f);
}

TEST_F(EarCalculatorTest, ClosedEyeHasLowEAR) {
    EyeLandmarks closed_eye = CreateClosedEye(40.0f);
    
    float ear = calculator_->CalculateSingleEyeEAR(closed_eye);
    
    EXPECT_GT(ear, 0.0f);    // Should be valid
    EXPECT_LT(ear, 0.1f);    // Should be very low for closed eye
}

TEST_F(EarCalculatorTest, WideOpenEyeHasHighEAR) {
    EyeLandmarks wide_eye = CreateSymmetricEye(30.0f, 20.0f); // Very tall eye
    
    float ear = calculator_->CalculateSingleEyeEAR(wide_eye);
    
    EXPECT_GT(ear, 0.3f);    // Should be high for wide open eye
    EXPECT_LT(ear, 1.0f);    // But still reasonable
}

TEST_F(EarCalculatorTest, InvalidLandmarksReturnNegativeEAR) {
    EyeLandmarks invalid_landmarks;
    
    // Test with extreme coordinates
    invalid_landmarks[0] = Point2f(-10000.0f, 0.0f);
    invalid_landmarks[1] = Point2f(10000.0f, 0.0f);
    // Leave others as default (0,0)
    
    float ear = calculator_->CalculateSingleEyeEAR(invalid_landmarks);
    EXPECT_LT(ear, 0.0f); // Invalid EAR
    
    // Test with zero-width eye  
    EyeLandmarks zero_width;
    for (int i = 0; i < 6; ++i) {
        zero_width[i] = Point2f(0.0f, static_cast<float>(i)); // All same x-coordinate
    }
    
    ear = calculator_->CalculateSingleEyeEAR(zero_width);
    EXPECT_LT(ear, 0.0f); // Should be invalid
}

TEST_F(EarCalculatorTest, StatisticsTracking) {
    EXPECT_EQ(calculator_->GetCalculationCount(), 0);
    
    FaceDetection detection;
    detection.valid = true;
    detection.left_eye = CreateSymmetricEye(30.0f, 10.0f);
    detection.right_eye = CreateSymmetricEye(30.0f, 10.0f);
    
    // Process several EAR calculations
    for (int i = 0; i < 5; ++i) {
        calculator_->CalculateEAR(detection, i * 1000);
    }
    
    EXPECT_EQ(calculator_->GetCalculationCount(), 5);
    
    // Reset and verify
    calculator_->ResetStatistics();
    EXPECT_EQ(calculator_->GetCalculationCount(), 0);
}

TEST_F(EarCalculatorTest, HandlesAsymmetricEyes) {
    FaceDetection detection;
    detection.valid = true;
    detection.left_eye = CreateSymmetricEye(30.0f, 10.0f);   // Normal eye
    detection.right_eye = CreateClosedEye(30.0f);           // Nearly closed eye
    
    EARResult result = calculator_->CalculateEAR(detection, 12345);
    
    EXPECT_TRUE(result.valid);
    EXPECT_GT(result.left_ear, result.right_ear); // Left more open than right
    EXPECT_GT(result.combined_ear, 0.0f);
    EXPECT_LT(result.combined_ear, result.left_ear); // Combined should be between them
    EXPECT_GT(result.combined_ear, result.right_ear);
}

TEST_F(EarCalculatorTest, ThreadSafetyOfStatistics) {
    // This test ensures statistics are updated atomically
    FaceDetection detection;
    detection.valid = true;
    detection.left_eye = CreateSymmetricEye(30.0f, 10.0f);
    detection.right_eye = CreateSymmetricEye(30.0f, 10.0f);
    
    // Simulate concurrent access
    std::vector<std::thread> threads;
    const int num_threads = 4;
    const int calculations_per_thread = 10;
    
    for (int t = 0; t < num_threads; ++t) {
        threads.emplace_back([&, t]() {
            for (int i = 0; i < calculations_per_thread; ++i) {
                calculator_->CalculateEAR(detection, t * 1000 + i);
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    EXPECT_EQ(calculator_->GetCalculationCount(), num_threads * calculations_per_thread);
}
