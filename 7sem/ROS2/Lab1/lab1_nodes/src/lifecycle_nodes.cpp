#include "rclcpp/rclcpp.hpp"
#include "rclcpp_lifecycle/lifecycle_node.hpp"

using namespace rclcpp_lifecycle;

class ManagedNode1 : public LifecycleNode
{
public:
    ManagedNode1() : LifecycleNode("managed_node_1") {}
};

class ManagedNode2 : public LifecycleNode
{
public:
    ManagedNode2() : LifecycleNode("managed_node_2") {}
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);

    auto node1 = std::make_shared<ManagedNode1>();
    auto node2 = std::make_shared<ManagedNode2>();

    rclcpp::executors::SingleThreadedExecutor executor;

    executor.add_node(node1->get_node_base_interface());
    executor.add_node(node2->get_node_base_interface());

    executor.spin();

    rclcpp::shutdown();
    return 0;
}
