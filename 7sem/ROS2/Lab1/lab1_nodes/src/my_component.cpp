#include "lab1_nodes/my_component.hpp"

namespace lab1_nodes
{

MyComponent::MyComponent(const rclcpp::NodeOptions & options)
    : Node("my_component", options)
{
}

}

#include "rclcpp_components/register_node_macro.hpp"

RCLCPP_COMPONENTS_REGISTER_NODE(lab1_nodes::MyComponent)
