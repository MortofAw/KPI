#pragma once

#include <memory>
#include <chrono>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float32.hpp"
#include "std_msgs/msg/bool.hpp"
#include "std_srvs/srv/trigger.hpp"

#include "lab4_testing/hardware_logger.hpp"

class BatteryMonitorNode : public rclcpp::Node {
public:
	explicit BatteryMonitorNode(
	    std::shared_ptr<HardwareLogger> logger,
	    std::chrono::milliseconds watchdog_period = std::chrono::seconds(1),
	    const rclcpp::NodeOptions& options = rclcpp::NodeOptions())
	    : Node("battery_monitor", options),
	      logger_(std::move(logger)),
	      last_voltage_(0.0f),
	      received_voltage_(false),
	      fault_(false)
    {
        emergency_pub_ = create_publisher<std_msgs::msg::Bool>(
            "/emergency_stop", 10);

        voltage_sub_ = create_subscription<std_msgs::msg::Float32>(
            "/battery_voltage", 10,
            [this](const std_msgs::msg::Float32::SharedPtr msg) {
                handle_voltage(msg->data);
            });

        reset_service_ = create_service<std_srvs::srv::Trigger>(
            "/reset_fault",
            [this](
                const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                std::shared_ptr<std_srvs::srv::Trigger::Response> response)
            {
                if (fault_ && received_voltage_ && last_voltage_ >= 10.5f) {
                    fault_ = false;
                    logger_->setStatusLed(GREEN);
                    publish_emergency(false);
                    response->success = true;
                    response->message = "Fault reset";
                } else {
                    response->success = false;
                    response->message = "Reset conditions not met";
                }
            });

        watchdog_timer_ = create_wall_timer(
            watchdog_period,
            [this]() { check_watchdog(); });
    }

private:
    void handle_voltage(float voltage)
    {
        received_voltage_ = true;
        last_voltage_ = voltage;

        if (voltage < 10.5f) {
            if (!fault_) {
                fault_ = true;
                logger_->logCriticalFault("UNDER_VOLTAGE", voltage);
                logger_->setStatusLed(RED);
                publish_emergency(true);
            }
        } else if (!fault_) {
            logger_->setStatusLed(GREEN);
            publish_emergency(false);
        }
    }

    void check_watchdog()
    {
        if (!received_voltage_ && !fault_) {
            fault_ = true;
            logger_->logCriticalFault("SENSOR_TIMEOUT", 0.0f);
            logger_->setStatusLed(RED);
            publish_emergency(true);
        }
    }

    void publish_emergency(bool value)
    {
        std_msgs::msg::Bool msg;
        msg.data = value;
        emergency_pub_->publish(msg);
    }

    std::shared_ptr<HardwareLogger> logger_;
    float last_voltage_;
    bool received_voltage_;
    bool fault_;

    rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr emergency_pub_;
    rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr voltage_sub_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr reset_service_;
    rclcpp::TimerBase::SharedPtr watchdog_timer_;
};
