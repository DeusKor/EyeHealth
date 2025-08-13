#include <gtest/gtest.h>
#include "eyehealth/infra/config.h"
#include <filesystem>
#include <fstream>

using namespace eyehealth::infra;

class ConfigTest : public ::testing::Test {
protected:
    void SetUp() override {
        test_config_path_ = std::filesystem::temp_directory_path() / "test_eyehealth_config.json";
        // Ensure clean state
        std::filesystem::remove(test_config_path_);
    }
    
    void TearDown() override {
        std::filesystem::remove(test_config_path_);
        Config::Reset();
    }
    
    std::filesystem::path test_config_path_;
};

TEST_F(ConfigTest, LoadCreatesDefaultConfigWhenFileDoesntExist) {
    bool result = Config::Load(test_config_path_);
    
    ASSERT_TRUE(result);
    EXPECT_TRUE(std::filesystem::exists(test_config_path_));
    
    // Check some default values
    EXPECT_EQ(Config::Get<int>("vision.camera_index"), 0);
    EXPECT_EQ(Config::Get<int>("vision.fps_limit"), 30);
    EXPECT_EQ(Config::Get<int>("wellness.min_blink_rate_per_minute"), 12);
}

TEST_F(ConfigTest, GetWithDefaultValue) {
    Config::Load(test_config_path_);
    
    // Test existing key
    EXPECT_EQ(Config::Get<int>("vision.camera_index", 999), 0);
    
    // Test non-existing key
    EXPECT_EQ(Config::Get<int>("nonexistent.key", 123), 123);
    EXPECT_EQ(Config::Get<std::string>("another.missing", "default"), "default");
}

TEST_F(ConfigTest, SetAndGetValues) {
    Config::Load(test_config_path_);
    
    Config::Set<int>("vision.camera_index", 2);
    Config::Set<std::string>("test.string_value", "hello");
    Config::Set<bool>("test.bool_value", true);
    
    EXPECT_EQ(Config::Get<int>("vision.camera_index"), 2);
    EXPECT_EQ(Config::Get<std::string>("test.string_value"), "hello");
    EXPECT_EQ(Config::Get<bool>("test.bool_value"), true);
}

TEST_F(ConfigTest, HasMethod) {
    Config::Load(test_config_path_);
    
    EXPECT_TRUE(Config::Has("vision.camera_index"));
    EXPECT_TRUE(Config::Has("wellness.min_blink_rate_per_minute"));
    EXPECT_FALSE(Config::Has("nonexistent.key"));
    EXPECT_FALSE(Config::Has("vision.nonexistent"));
}

TEST_F(ConfigTest, SaveAndLoadRoundtrip) {
    // First load
    Config::Load(test_config_path_);
    Config::Set<int>("test.value", 42);
    Config::Set<std::string>("test.name", "eyehealth");
    
    bool save_result = Config::Save();
    ASSERT_TRUE(save_result);
    
    // Reset and load again
    Config::Reset();
    EXPECT_EQ(Config::Get<int>("test.value", 0), 0);  // Should be default
    
    bool load_result = Config::Load(test_config_path_);
    ASSERT_TRUE(load_result);
    
    // Values should persist
    EXPECT_EQ(Config::Get<int>("test.value"), 42);
    EXPECT_EQ(Config::Get<std::string>("test.name"), "eyehealth");
}

TEST_F(ConfigTest, InvalidJsonHandling) {
    // Create invalid JSON file
    std::ofstream file(test_config_path_);
    file << "{ invalid json content }";
    file.close();
    
    bool result = Config::Load(test_config_path_);
    EXPECT_FALSE(result);
    EXPECT_FALSE(Config::GetLastError().empty());
    EXPECT_TRUE(Config::GetLastError().find("JSON parse error") != std::string::npos);
}
