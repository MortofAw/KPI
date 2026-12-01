
#include <chrono>
#include <cstdint>
#include <memory>
#include <thread>
#include <functional>

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "lab2_nodes/action/process_array.hpp"

using namespace std::chrono_literals;

class ArrayActionServer : public rclcpp::Node
{
public:
    using ProcessArray = lab2_nodes::action::ProcessArray;
    using GoalHandle = rclcpp_action::ServerGoalHandle<ProcessArray>;

    ArrayActionServer() : Node("array_action_server")
    {
        action_server_ = rclcpp_action::create_server<ProcessArray>(
            this,
            "process_array",

            std::bind(
                &ArrayActionServer::handle_goal,
                this,
                std::placeholders::_1,
                std::placeholders::_2
            ),

            std::bind(
                &ArrayActionServer::handle_cancel,
                this,
                std::placeholders::_1
            ),

            std::bind(
                &ArrayActionServer::handle_accepted,
                this,
                std::placeholders::_1
            )
        );

        RCLCPP_INFO(get_logger(), "Action server started");
    }

private:
    rclcpp_action::GoalResponse handle_goal(
        const rclcpp_action::GoalUUID & uuid,
        std::shared_ptr<const ProcessArray::Goal> goal)
    {
        (void)uuid;

        if (goal->data.empty()) {
            RCLCPP_WARN(get_logger(), "Empty array rejected");
            return rclcpp_action::GoalResponse::REJECT;
        }

        RCLCPP_INFO(get_logger(), "Goal accepted");

        return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
    }

    rclcpp_action::CancelResponse handle_cancel(
        const std::shared_ptr<GoalHandle> goal_handle)
    {
        (void)goal_handle;

        RCLCPP_INFO(get_logger(), "Cancel request received");

        return rclcpp_action::CancelResponse::ACCEPT;
    }

    void handle_accepted(
        const std::shared_ptr<GoalHandle> goal_handle)
    {
        std::thread(
            std::bind(
                &ArrayActionServer::execute,
                this,
                goal_handle
            )
        ).detach();
    }

    void execute(const std::shared_ptr<GoalHandle> goal_handle)
    {
        const auto goal = goal_handle->get_goal();

        auto feedback = std::make_shared<ProcessArray::Feedback>();
        auto result = std::make_shared<ProcessArray::Result>();

        int64_t sum = 0;

        for (size_t i = 0; i < goal->data.size(); ++i) {

            if (goal_handle->is_canceling()) {
                result->sum = sum;
                goal_handle->canceled(result);

                RCLCPP_INFO(get_logger(), "Goal canceled");
                return;
            }

            sum += goal->data[i];

            feedback->processed_count = i + 1;
            goal_handle->publish_feedback(feedback);

            RCLCPP_INFO(
                get_logger(),
                "Processed: %u/%zu",
                feedback->processed_count,
                goal->data.size()
            );

            std::this_thread::sleep_for(500ms);
        }

        result->sum = sum;

        goal_handle->succeed(result);

        RCLCPP_INFO(
            get_logger(),
            "Goal succeeded. Sum: %ld",
            static_cast<long>(sum)
        );
    }

    rclcpp_action::Server<ProcessArray>::SharedPtr action_server_;
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);

    rclcpp::spin(std::make_shared<ArrayActionServer>());

    rclcpp::shutdown();

    return 0;
}

