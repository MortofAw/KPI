#include <cctype>
#include <memory>
#include <string>
#include <functional>

#include "lab2_nodes/srv/reset_filter.hpp"
#include <rcl/service_introspection.h>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include <cstddef>

class DataFilter : public rclcpp::Node
{
public:
    DataFilter() : Node("data_filter")
    {
        auto qos = rclcpp::QoS(rclcpp::KeepLast(1));
        qos.transient_local();

		rclcpp::PublisherOptions publisher_options;
		
		publisher_options.qos_overriding_options =
		    rclcpp::QosOverridingOptions({
		        rclcpp::QosPolicyKind::History,
		        rclcpp::QosPolicyKind::Depth,
		        rclcpp::QosPolicyKind::Reliability,
		        rclcpp::QosPolicyKind::Durability
		    });
        publisher_options.event_callbacks.matched_callback =
            [this](rclcpp::MatchedInfo & info)
            {
                if (info.current_count > 0 && !subscription_) {
                    RCLCPP_INFO(
                        get_logger(),
                        "Subscriber connected. Enabling input."
                    );

                    subscription_ =
                        create_subscription<std_msgs::msg::String>(
                            "input_topic",
                            10,
                            std::bind(
                                &DataFilter::filter_callback,
                                this,
                                std::placeholders::_1
                            )
                        );
                }
                else if (info.current_count == 0 && subscription_) {
                    RCLCPP_INFO(
                        get_logger(),
                        "No subscribers. Disabling input."
                    );

                    subscription_.reset();
                }
            };

        publisher_ = create_publisher<std_msgs::msg::String>(
            "uppercase_topic",
            qos,
            publisher_options
        );

		reset_service_ =
		    create_service<lab2_nodes::srv::ResetFilter>(
		        "reset_filter",
		        [this](
		            const std::shared_ptr<lab2_nodes::srv::ResetFilter::Request> request,
		            std::shared_ptr<lab2_nodes::srv::ResetFilter::Response> response)
		        {
		            (void)request;
		
		            processed_count_ = 0;
		
		            response->success = true;
		            response->message = "Filter state reset";
		
		            RCLCPP_INFO(get_logger(), "Filter reset");
		        }
		    );
		
		reset_service_->configure_introspection(
		    get_clock(),
		    rclcpp::SystemDefaultsQoS(),
		    RCL_SERVICE_INTROSPECTION_CONTENTS
		);

        RCLCPP_INFO(get_logger(), "Data filter started");
    }

private:
    void filter_callback(
        const std_msgs::msg::String::SharedPtr msg)
    {
        auto output = std_msgs::msg::String();
        output.data = msg->data;

        for (char &c : output.data) {
            c = static_cast<char>(
                std::toupper(static_cast<unsigned char>(c))
            );
        }

        publisher_->publish(output);

		processed_count_++;
    }

    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr publisher_;
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr subscription_;

	size_t processed_count_ = 0;
	rclcpp::Service<lab2_nodes::srv::ResetFilter>::SharedPtr reset_service_;
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);

    rclcpp::spin(std::make_shared<DataFilter>());

    rclcpp::shutdown();
    return 0;
}

