#include <gtest/gtest.h>
#include "core/config_manager.h"
#include <fstream>
#include <cstdlib>

using namespace sentinel;

class ConfigManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        config_path_ = "/tmp/test_grid_sentinel_config.yaml";
        std::ofstream f(config_path_);
        f << R"(
log_level: debug

thermal:
  confidence_threshold: 0.8
  nms_iou_threshold: 0.5
  input_width: 640
  input_height: 640
  engine_path: /opt/models/test.engine

ercot:
  api_base_url: https://test.ercot.com/api
  api_key: test-key-123
  normal_poll_interval_sec: 600

risk_weights:
  thermal: 0.6
  grid: 0.25
  historical: 0.15

orbit:
  trigger_risk_threshold: 0.7
  critical_radius_m: 10.0
)";
    }

    void TearDown() override {
        std::remove(config_path_.c_str());
    }

    std::string config_path_;
};

TEST_F(ConfigManagerTest, LoadsSuccessfully) {
    ConfigManager mgr;
    EXPECT_TRUE(mgr.Load(config_path_));
}

TEST_F(ConfigManagerTest, ParsesThermalConfig) {
    ConfigManager mgr;
    mgr.Load(config_path_);
    EXPECT_FLOAT_EQ(mgr.Get().thermal.confidence_threshold, 0.8f);
    EXPECT_FLOAT_EQ(mgr.Get().thermal.nms_iou_threshold, 0.5f);
    EXPECT_EQ(mgr.Get().thermal.engine_path, "/opt/models/test.engine");
}

TEST_F(ConfigManagerTest, ParsesErcotConfig) {
    ConfigManager mgr;
    mgr.Load(config_path_);
    EXPECT_EQ(mgr.Get().ercot.api_base_url, "https://test.ercot.com/api");
    EXPECT_EQ(mgr.Get().ercot.api_key, "test-key-123");
    EXPECT_EQ(mgr.Get().ercot.normal_poll_interval_sec, 600);
}

TEST_F(ConfigManagerTest, ParsesRiskWeights) {
    ConfigManager mgr;
    mgr.Load(config_path_);
    EXPECT_DOUBLE_EQ(mgr.Get().risk_weights.thermal, 0.6);
    EXPECT_DOUBLE_EQ(mgr.Get().risk_weights.grid, 0.25);
    EXPECT_DOUBLE_EQ(mgr.Get().risk_weights.historical, 0.15);
}

TEST_F(ConfigManagerTest, ParsesOrbitConfig) {
    ConfigManager mgr;
    mgr.Load(config_path_);
    EXPECT_DOUBLE_EQ(mgr.Get().orbit.trigger_risk_threshold, 0.7);
    EXPECT_FLOAT_EQ(mgr.Get().orbit.critical_radius_m, 10.0f);
}

TEST_F(ConfigManagerTest, MissingFileReturnsFalse) {
    ConfigManager mgr;
    EXPECT_FALSE(mgr.Load("/nonexistent/path.yaml"));
}

TEST_F(ConfigManagerTest, DefaultValues) {
    ConfigManager mgr;
    // Without loading, defaults should be set
    EXPECT_FLOAT_EQ(mgr.Get().thermal.confidence_threshold, 0.7f);
    EXPECT_EQ(mgr.Get().ercot.normal_poll_interval_sec, 300);
    EXPECT_DOUBLE_EQ(mgr.Get().risk_weights.thermal, 0.5);
}
