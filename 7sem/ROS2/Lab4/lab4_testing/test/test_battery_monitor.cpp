#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <rtest/includes_mock.hpp>
#include <rtest/publisher_mock.hpp>
#include <rtest/subscription_mock.hpp>
#include <rtest/create_timer_mock.hpp>

#include "lab4_testing/battery_monitor_node.hpp"

#include <rtest/service_mock.hpp>

using namespace testing;

class MockHardwareLogger : public HardwareLogger {
public:
    MOCK_METHOD(void, logCriticalFault,
        (const std::string&, float), (override));

    MOCK_METHOD(void, setStatusLed,
        (int), (override));
};

class BatteryMonitorTest : public Test {
protected:
    rclcpp::Context::SharedPtr context;
    std::shared_ptr<StrictMock<MockHardwareLogger>> logger;
    std::shared_ptr<BatteryMonitorNode> node;

    void SetUp() override {
        context = std::make_shared<rclcpp::Context>();
        context->init(0, nullptr);

        rclcpp::NodeOptions options;
        options.context(context);

        logger = std::make_shared<StrictMock<MockHardwareLogger>>();
        node = std::make_shared<BatteryMonitorNode>(
            logger, std::chrono::seconds(1), options);
    }

    void TearDown() override {
        node.reset();
        logger.reset();

        context->shutdown("Test completed");
        context.reset();
    }

    auto subscription() {
        return rtest::findSubscription<std_msgs::msg::Float32>(
            node, "/battery_voltage");
    }

    auto publisher() {
        return rtest::findPublisher<std_msgs::msg::Bool>(
            node, "/emergency_stop");
    }

    void send_voltage(float voltage) {
        auto msg = std::make_shared<std_msgs::msg::Float32>();
        msg->data = voltage;
        subscription()->handle_message(msg);
    }
};

TEST_F(BatteryMonitorTest, NormalVoltage) {
    auto pub = publisher();
    ASSERT_TRUE(pub);

    std_msgs::msg::Bool expected;
    expected.data = false;

    EXPECT_CALL(*logger, setStatusLed(GREEN));
    EXPECT_CALL(*pub, publish(expected));

    send_voltage(12.4f);
}

TEST_F(BatteryMonitorTest, LowVoltage) {
    auto pub = publisher();
    ASSERT_TRUE(pub);

    std_msgs::msg::Bool expected;
    expected.data = true;

    EXPECT_CALL(*logger,
        logCriticalFault("UNDER_VOLTAGE", FloatEq(9.8f)));
    EXPECT_CALL(*logger, setStatusLed(RED));
    EXPECT_CALL(*pub, publish(expected));

    send_voltage(9.8f);
}

TEST_F(BatteryMonitorTest, WatchdogTimeout) {
    auto pub = publisher();
    auto timers = rtest::findTimers(node);

    ASSERT_TRUE(pub);
    ASSERT_EQ(timers.size(), 1u);

    std_msgs::msg::Bool expected;
    expected.data = true;

    EXPECT_CALL(*logger,
        logCriticalFault("SENSOR_TIMEOUT", FloatEq(0.0f)));
    EXPECT_CALL(*logger, setStatusLed(RED));
    EXPECT_CALL(*pub, publish(expected));

    timers[0]->execute_callback(nullptr);
}

TEST_F(BatteryMonitorTest, ResetFault) {

    auto pub = publisher();
    auto service = rtest::findService<std_srvs::srv::Trigger>(
        node, "/reset_fault");

    ASSERT_TRUE(pub);
    ASSERT_TRUE(service);

    std_msgs::msg::Bool emergency_on;
    emergency_on.data = true;

    std_msgs::msg::Bool emergency_off;
    emergency_off.data = false;

    EXPECT_CALL(*logger,
        logCriticalFault("UNDER_VOLTAGE", FloatEq(9.8f)));

    EXPECT_CALL(*logger, setStatusLed(RED));
    EXPECT_CALL(*pub, publish(emergency_on));

    send_voltage(9.8f);

    send_voltage(12.0f);

    EXPECT_CALL(*logger, setStatusLed(GREEN));
    EXPECT_CALL(*pub, publish(emergency_off));

    EXPECT_CALL(*service, send_response(testing::_, testing::_))
        .WillOnce([](rmw_request_id_t&,
                     std_srvs::srv::Trigger::Response& response) {
            EXPECT_TRUE(response.success);
        });

    auto request = std::make_shared<std_srvs::srv::Trigger::Request>();
    auto header = std::make_shared<rmw_request_id_t>();

    service->handle_request(header, request);
}
