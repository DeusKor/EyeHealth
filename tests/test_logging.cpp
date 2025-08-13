#include <gtest/gtest.h>
#include "eyehealth/infra/logging.h"
#include <sstream>

using namespace eyehealth::infra;

class LoggingTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Initialize with trace level for testing
        Logger::Initialize(spdlog::level::trace);
    }
    
    void TearDown() override {
        Logger::Shutdown();
    }
};

TEST_F(LoggingTest, InitializationCreatesLogger) {
    auto logger = Logger::GetLogger();
    ASSERT_NE(logger, nullptr);
    EXPECT_EQ(logger->name(), "eyehealth");
}

TEST_F(LoggingTest, LoggingMacrosWork) {
    // Test that macros don't crash - output verification would require
    // custom sinks, which is beyond scope of basic functionality test
    EH_TRACE("Trace message");
    EH_DEBUG("Debug message");
    EH_INFO("Info message");
    EH_WARN("Warning message");
    EH_ERROR("Error message");
    EH_CRITICAL("Critical message");
    
    // If we reach here without crashing, the macros work
    SUCCEED();
}

TEST_F(LoggingTest, LoggerPersistsAcrossGets) {
    auto logger1 = Logger::GetLogger();
    auto logger2 = Logger::GetLogger();
    
    EXPECT_EQ(logger1, logger2);
}

TEST(LoggingTestWithoutSetup, HandlesMissingLogger) {
    // Before initialization, logger should be null
    auto logger = Logger::GetLogger();
    
    // Macros should handle null logger gracefully
    EH_INFO("This should not crash");
    SUCCEED();
}
