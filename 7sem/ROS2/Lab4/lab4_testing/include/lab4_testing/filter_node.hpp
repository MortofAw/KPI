#pragma once

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64.hpp"
#include "lab4_testing/low_pass_filter.hpp"

class FilterNode : public rclcpp::Node {
public:
	FilterNode(const rclcpp::NodeOptions& options = rclcpp::NodeOptions())
	    : Node("filter_node", options), filter_(0.2) { 
 			publisher_ = create_publisher<std_msgs::msg::Float64>(
            "/filtered_position", 10);

        subscription_ = create_subscription<std_msgs::msg::Float64>(
            "/raw_position", 10,
            [this](const std_msgs::msg::Float64::SharedPtr msg) {
                std_msgs::msg::Float64 output;
                output.data = filter_.update(msg->data);
                publisher_->publish(output);
            });
    }

private:
    lab4_testing::LowPassFilter filter_;

    rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr publisher_;
    rclcpp::Subscription<std_msgs::msg::Float64>::SharedPtr subscription_;
};
