#include <gtest/gtest.h>
#include <memory>
#include <cmath>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"
#include "lab4_testing/low_pass_filter.hpp"

#include "lab4_testing/filter_node.hpp"
#include "rclcpp/executors/single_threaded_executor.hpp"
#include <chrono>
#include <thread>
#include <cstdlib>

using lab4_testing::LowPassFilter;

TEST(FilterTest, BasicFiltering) {
    LowPassFilter filter(0.5);
    EXPECT_DOUBLE_EQ(filter.update(10.0), 10.0);
    EXPECT_DOUBLE_EQ(filter.update(20.0), 15.0);
}

TEST(FilterTest, RejectsInvalidAlpha) {
    EXPECT_THROW(LowPassFilter(0.0), std::invalid_argument);
    EXPECT_THROW(LowPassFilter(1.1), std::invalid_argument);
}

class FilterFixture : public ::testing::Test {
protected:
    void SetUp() override {
        filter = std::make_unique<LowPassFilter>(0.5);
    }

    void TearDown() override {
        filter.reset();
    }

    std::unique_ptr<LowPassFilter> filter;
};

TEST_F(FilterFixture, FiltersSequence) {
    auto result = filter->process({10.0, 20.0, 30.0});
    ASSERT_EQ(result.size(), 3u);
    EXPECT_DOUBLE_EQ(result[1], 15.0);
    EXPECT_DOUBLE_EQ(result[2], 22.5);
}

TEST_F(FilterFixture, RejectsEmptyArray) {
    EXPECT_THROW(filter->process({}), std::invalid_argument);
}

TEST_F(FilterFixture, RejectsNan) {
    EXPECT_THROW(filter->update(NAN), std::invalid_argument);
}
class FilterNodeFixture : public ::testing::Test {
protected:
    void SetUp() override {
        context = std::make_shared<rclcpp::Context>();
        context->init(0, nullptr);

        rclcpp::NodeOptions node_options;
        node_options.context(context);

        filter_node = std::make_shared<FilterNode>(node_options);
        test_node = std::make_shared<rclcpp::Node>(
            "filter_test_node", node_options);

        rclcpp::ExecutorOptions executor_options;
        executor_options.context = context;

        executor = std::make_unique<
            rclcpp::executors::SingleThreadedExecutor>(
                executor_options);

        publisher = test_node->create_publisher<std_msgs::msg::Float64>(
            "/raw_position", 10);

        subscription = test_node->create_subscription<std_msgs::msg::Float64>(
            "/filtered_position", 10,
            [this](const std_msgs::msg::Float64::SharedPtr msg) {
                received_value = msg->data;
                message_received = true;
            });

        executor->add_node(filter_node);
        executor->add_node(test_node);
    }

    void TearDown() override {
        executor->remove_node(filter_node);
        executor->remove_node(test_node);

        executor.reset();
        subscription.reset();
        publisher.reset();
        filter_node.reset();
        test_node.reset();

		context->shutdown("Test completed");
        context.reset();
    }

    std::shared_ptr<rclcpp::Context> context;

    std::unique_ptr<rclcpp::executors::SingleThreadedExecutor> executor;

    rclcpp::Node::SharedPtr filter_node;
    rclcpp::Node::SharedPtr test_node;

    rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr publisher;
    rclcpp::Subscription<std_msgs::msg::Float64>::SharedPtr subscription;

    bool message_received = false;
    double received_value = 0.0;
};

TEST_F(FilterNodeFixture, PublishesFilteredValue) {
    std_msgs::msg::Float64 message;
    message.data = 10.0;

    publisher->publish(message);

    for (int i = 0; i < 100 && !message_received; ++i) {
        executor->spin_some();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    ASSERT_TRUE(message_received);
    EXPECT_DOUBLE_EQ(received_value, 10.0);
}

TEST(FilterDeathTest, EmptyArrayTerminatesProcess) {
    EXPECT_DEATH({
        try {
            LowPassFilter filter(0.5);
            filter.process({});
        } catch (...) {
            std::abort();
        }
    }, "");
}

TEST(FilterDeathTest, NanTerminatesProcess) {
    EXPECT_DEATH({
        try {
            LowPassFilter filter(0.5);
            filter.update(NAN);
        } catch (...) {
            std::abort();
        }
    }, "");
}
