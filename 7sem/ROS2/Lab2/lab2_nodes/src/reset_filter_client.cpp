#include <chrono>
#include <memory>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "rcl/service_introspection.h"
#include "lab2_nodes/srv/reset_filter.hpp"

using namespace std::chrono_literals;

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);

    auto node = std::make_shared<rclcpp::Node>("reset_filter_client");

    using ResetFilter = lab2_nodes::srv::ResetFilter;

    auto client = node->create_client<ResetFilter>("reset_filter");

    client->configure_introspection(
        node->get_clock(),
        rclcpp::SystemDefaultsQoS(),
        RCL_SERVICE_INTROSPECTION_CONTENTS
    );

    rclcpp::executors::SingleThreadedExecutor executor;
    executor.add_node(node);

    std::thread spin_thread([&executor]() {
        executor.spin();
    });

    if (!client->wait_for_service(5s)) {
        RCLCPP_ERROR(node->get_logger(), "Service unavailable");

        executor.cancel();
        spin_thread.join();
        rclcpp::shutdown();
        return 1;
    }

    auto request = std::make_shared<ResetFilter::Request>();

    auto future = client->async_send_request(request);

    if (future.wait_for(5s) == std::future_status::ready) {
        auto response = future.get();

        RCLCPP_INFO(
            node->get_logger(),
            "Success: %s, Message: %s",
            response->success ? "true" : "false",
            response->message.c_str()
        );
    } else {
        client->remove_pending_request(future);

        RCLCPP_ERROR(node->get_logger(), "Service call timed out");
    }

    executor.cancel();
    spin_thread.join();

    rclcpp::shutdown();

    return 0;
}
