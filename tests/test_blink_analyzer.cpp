#include <gtest/gtest.h>
#include "eyehealth/core/blink_analyzer.h"
#include <vector>
#include <chrono>
#include <thread>

using namespace eyehealth::core;
using namespace eyehealth::vision;

class BlinkAnalyzerTest : public ::testing::Test {
protected:
    void SetUp() override {
        config_ = BlinkAnalysisConfig{};
        config_.ear_threshold = 0.25f;
        config_.ear_open_threshold = 0.28f;
        config_.min_blink_duration_ms = 80;
        config_.max_blink_duration_ms = 400;
        config_.sluggish_threshold_ms = 800;
        config_.debounce_time_ms = 50;
        
        analyzer_ = std::make_unique<BlinkAnalyzer>(config_);
        
        // Clear event vectors
        blink_events_.clear();
        sluggish_events_.clear();
        
        // Set up callbacks
        analyzer_->SetBlinkCallback([this](const BlinkEvent& event) {
            blink_events_.push_back(event);
        });
        
        analyzer_->SetSluggishEyeCallback([this](const SluggishEyeEvent& event) {
            sluggish_events_.push_back(event);
        });
    }
    
    EARResult CreateEARResult(float ear_value, uint64_t timestamp_ms) {
        EARResult result;
        result.combined_ear = ear_value;
        result.left_ear = ear_value;
        result.right_ear = ear_value;
        result.valid = true;
        result.timestamp_ms = timestamp_ms;
        return result;
    }
    
    BlinkAnalysisConfig config_;
    std::unique_ptr<BlinkAnalyzer> analyzer_;
    std::vector<BlinkEvent> blink_events_;
    std::vector<SluggishEyeEvent> sluggish_events_;
};

TEST_F(BlinkAnalyzerTest, InitialStateIsUnknown) {
    EXPECT_EQ(analyzer_->GetCurrentEyeState(), BlinkAnalyzer::EyeState::UNKNOWN);
    EXPECT_EQ(analyzer_->GetTimeSinceLastBlinkMs(), 0);
}

TEST_F(BlinkAnalyzerTest, OpenEyeStateDetection) {
    // Process high EAR values (eyes open)
    EARResult open_ear = CreateEARResult(0.35f, 1000);
    analyzer_->ProcessEAR(open_ear);
    
    // Wait for debounce time
    std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
    
    EARResult open_ear2 = CreateEARResult(0.35f, 1000 + config_.debounce_time_ms + 10);
    analyzer_->ProcessEAR(open_ear2);
    
    EXPECT_EQ(analyzer_->GetCurrentEyeState(), BlinkAnalyzer::EyeState::OPEN);
}

TEST_F(BlinkAnalyzerTest, NormalBlinkDetection) {
    uint64_t base_time = 1000;
    
    // Start with eyes open
    analyzer_->ProcessEAR(CreateEARResult(0.35f, base_time));
    std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
    analyzer_->ProcessEAR(CreateEARResult(0.35f, base_time + 100));
    
    // Blink sequence: open -> closing -> closed -> opening -> open
    analyzer_->ProcessEAR(CreateEARResult(0.20f, base_time + 200));  // closing
    std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
    analyzer_->ProcessEAR(CreateEARResult(0.15f, base_time + 250));  // closed
    analyzer_->ProcessEAR(CreateEARResult(0.15f, base_time + 300));  // still closed
    analyzer_->ProcessEAR(CreateEARResult(0.30f, base_time + 350));  // opening
    std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
    analyzer_->ProcessEAR(CreateEARResult(0.35f, base_time + 400));  // open
    
    // Should detect one normal blink
    EXPECT_EQ(blink_events_.size(), 1);
    EXPECT_EQ(blink_events_[0].type, BlinkEvent::NORMAL);
    EXPECT_GE(blink_events_[0].duration_ms, config_.min_blink_duration_ms);
    EXPECT_LE(blink_events_[0].duration_ms, config_.max_blink_duration_ms);
}

TEST_F(BlinkAnalyzerTest, SlowBlinkDetection) {
    uint64_t base_time = 1000;
    
    // Start with eyes open
    analyzer_->ProcessEAR(CreateEARResult(0.35f, base_time));
    std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
    analyzer_->ProcessEAR(CreateEARResult(0.35f, base_time + 100));
    
    // Slow blink: closed for longer than normal
    analyzer_->ProcessEAR(CreateEARResult(0.20f, base_time + 200));  // closing
    std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
    analyzer_->ProcessEAR(CreateEARResult(0.15f, base_time + 250));  // closed
    
    // Stay closed for longer than max_blink_duration_ms
    analyzer_->ProcessEAR(CreateEARResult(0.15f, base_time + 250 + config_.max_blink_duration_ms + 100));
    analyzer_->ProcessEAR(CreateEARResult(0.30f, base_time + 250 + config_.max_blink_duration_ms + 150)); // opening
    std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
    analyzer_->ProcessEAR(CreateEARResult(0.35f, base_time + 250 + config_.max_blink_duration_ms + 200)); // open
    
    // Should detect one slow blink
    EXPECT_EQ(blink_events_.size(), 1);
    EXPECT_EQ(blink_events_[0].type, BlinkEvent::SLOW);
    EXPECT_GT(blink_events_[0].duration_ms, config_.max_blink_duration_ms);
}

TEST_F(BlinkAnalyzerTest, IncompleteBlinkDetection) {
    // Create a blink with 50ms duration (less than 80ms minimum)
    
    // For this test, let's use a smaller debounce time to make timing easier
    config_.debounce_time_ms = 10; // Much smaller debounce time
    analyzer_->UpdateConfig(config_);
    
    uint64_t base_time = 1000;
    
    // Start with eyes open - establish OPEN state
    analyzer_->ProcessEAR(CreateEARResult(0.35f, base_time));
    std::this_thread::sleep_for(std::chrono::milliseconds(15)); // Wait for debounce
    analyzer_->ProcessEAR(CreateEARResult(0.35f, base_time + 50));
    
    // Start closing
    uint64_t closing_time = base_time + 100;
    analyzer_->ProcessEAR(CreateEARResult(0.20f, closing_time));
    std::this_thread::sleep_for(std::chrono::milliseconds(15)); // Wait for debounce
    
    // Transition to closed - this sets eye_closed_start_timestamp_
    uint64_t closed_time = closing_time + 15;
    analyzer_->ProcessEAR(CreateEARResult(0.15f, closed_time));
    std::this_thread::sleep_for(std::chrono::milliseconds(15)); // Wait for debounce to enter CLOSED state
    
    // Open after exactly 50ms from closed_time (much less than 80ms minimum)
    uint64_t opening_time = closed_time + 50; // Exactly 50ms duration
    analyzer_->ProcessEAR(CreateEARResult(0.30f, opening_time)); // Start opening
    std::this_thread::sleep_for(std::chrono::milliseconds(15)); // Wait for debounce
    
    // Complete transition to OPEN - this triggers the blink event
    uint64_t open_time = opening_time + 15;
    analyzer_->ProcessEAR(CreateEARResult(0.35f, open_time));
    std::this_thread::sleep_for(std::chrono::milliseconds(15)); // Final debounce
    
    // Should detect one incomplete blink with ~50ms duration
    EXPECT_EQ(blink_events_.size(), 1);
    if (blink_events_.size() > 0) {
        EXPECT_LT(blink_events_[0].duration_ms, config_.min_blink_duration_ms) 
            << "Actual duration: " << blink_events_[0].duration_ms << "ms, expected < " << config_.min_blink_duration_ms;
        EXPECT_EQ(blink_events_[0].type, BlinkEvent::INCOMPLETE);
    }
}

TEST_F(BlinkAnalyzerTest, SluggishEyeDetection) {
    uint64_t base_time = 1000;
    
    // Start with eyes open
    analyzer_->ProcessEAR(CreateEARResult(0.35f, base_time));
    std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
    analyzer_->ProcessEAR(CreateEARResult(0.35f, base_time + 100));
    
    // Close eyes
    analyzer_->ProcessEAR(CreateEARResult(0.20f, base_time + 200));  // closing
    std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
    analyzer_->ProcessEAR(CreateEARResult(0.15f, base_time + 250));  // closed
    
    // Stay closed for longer than sluggish threshold
    analyzer_->ProcessEAR(CreateEARResult(0.15f, base_time + 250 + config_.sluggish_threshold_ms + 100));
    
    EXPECT_EQ(analyzer_->GetCurrentEyeState(), BlinkAnalyzer::EyeState::SLUGGISH);
    EXPECT_EQ(sluggish_events_.size(), 1);
    EXPECT_EQ(sluggish_events_[0].type, SluggishEyeEvent::Type::STARTED);
    
    // Open eyes to end sluggish state
    analyzer_->ProcessEAR(CreateEARResult(0.30f, base_time + 250 + config_.sluggish_threshold_ms + 200)); // opening
    std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
    analyzer_->ProcessEAR(CreateEARResult(0.35f, base_time + 250 + config_.sluggish_threshold_ms + 250)); // open
    
    EXPECT_EQ(analyzer_->GetCurrentEyeState(), BlinkAnalyzer::EyeState::OPEN);
    EXPECT_EQ(sluggish_events_.size(), 2);
    EXPECT_EQ(sluggish_events_[1].type, SluggishEyeEvent::Type::ENDED);
}

TEST_F(BlinkAnalyzerTest, HysteresisPreventsFalsePositives) {
    uint64_t base_time = 1000;
    
    // EAR value right at the threshold should not cause rapid state changes
    float threshold_ear = (config_.ear_threshold + config_.ear_open_threshold) / 2.0f;
    
    // Process several values around the threshold
    for (int i = 0; i < 10; ++i) {
        float ear = threshold_ear + (i % 2 == 0 ? -0.01f : 0.01f); // Alternate slightly above/below
        analyzer_->ProcessEAR(CreateEARResult(ear, base_time + i * 10));
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    
    // Should not generate spurious blinks due to noise
    EXPECT_EQ(blink_events_.size(), 0);
}

TEST_F(BlinkAnalyzerTest, StatisticsTracking) {
    // Generate multiple blinks of different types
    uint64_t base_time = 1000;
    
    auto processNormalBlink = [&](uint64_t start_time) {
        analyzer_->ProcessEAR(CreateEARResult(0.35f, start_time));
        std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
        analyzer_->ProcessEAR(CreateEARResult(0.35f, start_time + 50));
        analyzer_->ProcessEAR(CreateEARResult(0.20f, start_time + 100));
        std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
        analyzer_->ProcessEAR(CreateEARResult(0.15f, start_time + 150));
        analyzer_->ProcessEAR(CreateEARResult(0.30f, start_time + 250)); // Normal duration
        std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
        analyzer_->ProcessEAR(CreateEARResult(0.35f, start_time + 300));
    };
    
    // Process 3 normal blinks
    processNormalBlink(base_time);
    processNormalBlink(base_time + 1000);
    processNormalBlink(base_time + 2000);
    
    auto stats = analyzer_->GetStatistics();
    EXPECT_EQ(stats.total_blinks, 3);
    EXPECT_EQ(stats.normal_blinks, 3);
    EXPECT_EQ(stats.slow_blinks, 0);
    EXPECT_EQ(stats.incomplete_blinks, 0);
    EXPECT_GT(stats.total_analysis_time_ms, 0);
    EXPECT_GT(stats.average_ear, 0.0f);
    
    // Reset statistics
    analyzer_->ResetStatistics();
    stats = analyzer_->GetStatistics();
    EXPECT_EQ(stats.total_blinks, 0);
    EXPECT_EQ(stats.normal_blinks, 0);
    EXPECT_EQ(stats.average_ear, 0.0f);
}

TEST_F(BlinkAnalyzerTest, ConfigurationUpdate) {
    // Start with some initial state - eyes open
    uint64_t base_time = 1000;
    analyzer_->ProcessEAR(CreateEARResult(0.35f, base_time));
    std::this_thread::sleep_for(std::chrono::milliseconds(config_.debounce_time_ms + 10));
    analyzer_->ProcessEAR(CreateEARResult(0.35f, base_time + config_.debounce_time_ms + 10));
    
    // Should be in OPEN state now
    EXPECT_EQ(analyzer_->GetCurrentEyeState(), BlinkAnalyzer::EyeState::OPEN);
    
    // Test that configuration can be updated during runtime
    BlinkAnalysisConfig new_config = config_;
    new_config.ear_threshold = 0.15f; // Make less sensitive (higher threshold to be considered closed)
    new_config.ear_open_threshold = 0.18f; // Adjust open threshold accordingly
    
    analyzer_->UpdateConfig(new_config);
    
    // Now test with an EAR value that would be closed under old config but open under new
    uint64_t test_time = base_time + 200;
    analyzer_->ProcessEAR(CreateEARResult(0.20f, test_time)); // Above new threshold (0.15), below old threshold (0.25)
    std::this_thread::sleep_for(std::chrono::milliseconds(new_config.debounce_time_ms + 10));
    analyzer_->ProcessEAR(CreateEARResult(0.20f, test_time + new_config.debounce_time_ms + 10));
    
    // Should remain OPEN since 0.20 > new threshold of 0.15
    EXPECT_EQ(analyzer_->GetCurrentEyeState(), BlinkAnalyzer::EyeState::OPEN);
    
    // Now test with EAR below the new threshold
    analyzer_->ProcessEAR(CreateEARResult(0.10f, test_time + 200)); // Below new threshold
    std::this_thread::sleep_for(std::chrono::milliseconds(new_config.debounce_time_ms + 10));
    analyzer_->ProcessEAR(CreateEARResult(0.10f, test_time + 200 + new_config.debounce_time_ms + 10));
    
    // Should transition to CLOSED since 0.10 < new threshold of 0.15
    EXPECT_EQ(analyzer_->GetCurrentEyeState(), BlinkAnalyzer::EyeState::CLOSED);
}

TEST_F(BlinkAnalyzerTest, InvalidEARResultsIgnored) {
    EARResult invalid_result;
    invalid_result.valid = false;
    invalid_result.combined_ear = 0.5f; // Doesn't matter since invalid
    invalid_result.timestamp_ms = 1000;
    
    analyzer_->ProcessEAR(invalid_result);
    
    // State should remain unknown since no valid data processed
    EXPECT_EQ(analyzer_->GetCurrentEyeState(), BlinkAnalyzer::EyeState::UNKNOWN);
    
    auto stats = analyzer_->GetStatistics();
    EXPECT_EQ(stats.total_analysis_time_ms, 0); // No processing time recorded
}
