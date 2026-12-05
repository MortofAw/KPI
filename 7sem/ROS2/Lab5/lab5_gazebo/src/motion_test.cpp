#include <chrono>
#include <cmath>
#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "nav_msgs/msg/odometry.hpp"

using namespace std::chrono_literals;

class MotionTest : public rclcpp::Node
{
public:
    MotionTest() : Node("motion_test")
    {
        cmd_pub_ = create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);

        odom_sub_ = create_subscription<nav_msgs::msg::Odometry>(
            "/odom", 10,
            std::bind(&MotionTest::odom_callback, this, std::placeholders::_1));

        RCLCPP_INFO(get_logger(), "Waiting for odometry...");
    }

private:
    enum class State { WAIT_START, MOVING, WAIT_STOP };
    State state_ = State::WAIT_START;

    double initial_x_ = 0.0;

    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_pub_;
    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr odom_sub_;
    rclcpp::TimerBase::SharedPtr timer_;

    void publish_velocity(double speed)
    {
        geometry_msgs::msg::Twist msg;
        msg.linear.x = speed;
        cmd_pub_->publish(msg);
    }

    void odom_callback(const nav_msgs::msg::Odometry::SharedPtr msg)
    {
        if (state_ == State::WAIT_START)
        {
            initial_x_ = msg->pose.pose.position.x;

            RCLCPP_INFO(get_logger(), "Initial X: %.3f", initial_x_);

            state_ = State::MOVING;
            publish_velocity(0.2);

            RCLCPP_INFO(get_logger(), "Moving at 0.2 m/s for 3 simulation seconds");

            timer_ = rclcpp::create_timer(
                this, get_clock(), 3s,
                std::bind(&MotionTest::stop_robot, this));
        }
        else if (state_ == State::WAIT_STOP)
        {
            double speed = msg->twist.twist.linear.x;

            if (std::abs(speed) < 0.01)
            {
                double final_x = msg->pose.pose.position.x;
                double displacement = final_x - initial_x_;
                double error = std::abs(displacement - 0.6);

                RCLCPP_INFO(get_logger(), "Final X: %.3f", final_x);
                RCLCPP_INFO(get_logger(), "Displacement: %.3f m", displacement);

                if (error <= 0.05)
                    RCLCPP_INFO(get_logger(), "TEST PASSED");
                else
                    RCLCPP_ERROR(get_logger(), "TEST FAILED");

                rclcpp::shutdown();
            }
        }
    }

    void stop_robot()
    {
        timer_->cancel();
        publish_velocity(0.0);
        state_ = State::WAIT_STOP;

        RCLCPP_INFO(get_logger(), "Stop command sent. Waiting for odometry...");
    }
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<MotionTest>());
    rclcpp::shutdown();
    return 0;
}

