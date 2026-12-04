#include <chrono>
#include <memory>
#include <string>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "ament_index_cpp/get_package_share_directory.hpp"
#include "behaviortree_cpp/bt_factory.h"

class CheckSupplies : public BT::SyncActionNode
{
public:
  CheckSupplies(
    const std::string & name,
    const BT::NodeConfig & config,
    rclcpp::Logger logger)
  : BT::SyncActionNode(name, config), logger_(logger) {}

  static BT::PortsList providedPorts()
  {
    return {BT::InputPort<bool>("available")};
  }

  BT::NodeStatus tick() override
  {
    bool available;

    if (!getInput("available", available)) {
      return BT::NodeStatus::FAILURE;
    }

    if (!available) {
      RCLCPP_ERROR(logger_, "Pillows or linen are unavailable");
      return BT::NodeStatus::FAILURE;
    }

    RCLCPP_INFO(logger_, "Pillows and linen are available");
    return BT::NodeStatus::SUCCESS;
  }

private:
  rclcpp::Logger logger_;
};

class CleanBed : public BT::SyncActionNode
{
public:
  CleanBed(
    const std::string & name,
    const BT::NodeConfig & config,
    rclcpp::Logger logger)
  : BT::SyncActionNode(name, config), logger_(logger) {}

  static BT::PortsList providedPorts()
  {
    return {BT::InputPort<int>("success_after")};
  }

  BT::NodeStatus tick() override
  {
    int success_after;

    if (!getInput("success_after", success_after)) {
      return BT::NodeStatus::FAILURE;
    }

    ++attempts_;
    RCLCPP_INFO(
      logger_, "Cleaning attempt %d of 3", attempts_);

    if (success_after >= 1 && attempts_ >= success_after) {
      RCLCPP_INFO(logger_, "Bed cleaning successful");
      return BT::NodeStatus::SUCCESS;
    }

    RCLCPP_WARN(logger_, "Stains remain");
    return BT::NodeStatus::FAILURE;
  }

private:
  int attempts_ = 0;
  rclcpp::Logger logger_;
};

class ReplaceLinen : public BT::SyncActionNode
{
public:
  ReplaceLinen(
    const std::string & name,
    const BT::NodeConfig & config,
    rclcpp::Logger logger)
  : BT::SyncActionNode(name, config), logger_(logger) {}

  static BT::PortsList providedPorts()
  {
    return {};
  }

  BT::NodeStatus tick() override
  {
    RCLCPP_INFO(logger_, "Replacing bed linen");
    return BT::NodeStatus::SUCCESS;
  }

private:
  rclcpp::Logger logger_;
};

class SelectDuvet : public BT::SyncActionNode
{
public:
  SelectDuvet(
    const std::string & name,
    const BT::NodeConfig & config,
    rclcpp::Logger logger)
  : BT::SyncActionNode(name, config), logger_(logger) {}

  static BT::PortsList providedPorts()
  {
    return {BT::InputPort<std::string>("season")};
  }

  BT::NodeStatus tick() override
  {
    std::string season;

    if (!getInput("season", season)) {
      return BT::NodeStatus::FAILURE;
    }

    if (season == "winter") {
      RCLCPP_INFO(logger_, "Selected warm winter duvet");
    } else if (season == "summer") {
      RCLCPP_INFO(logger_, "Selected light summer duvet");
    } else if (season == "spring" || season == "autumn") {
      RCLCPP_INFO(logger_, "Selected medium duvet");
    } else {
      RCLCPP_ERROR(logger_, "Unknown season: %s", season.c_str());
      return BT::NodeStatus::FAILURE;
    }

    return BT::NodeStatus::SUCCESS;
  }

private:
  rclcpp::Logger logger_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = rclcpp::Node::make_shared("hotel_cleaning_bt");

  node->declare_parameter<bool>("supplies_available", true);
  node->declare_parameter<int>("cleaning_success_after", 2);
  node->declare_parameter<std::string>("season", "winter");

  auto blackboard = BT::Blackboard::create();

  blackboard->set(
    "supplies_available",
    node->get_parameter("supplies_available").as_bool());

  blackboard->set(
    "cleaning_success_after",
    static_cast<int>(
      node->get_parameter("cleaning_success_after").as_int()));

  blackboard->set(
    "season",
    node->get_parameter("season").as_string());

  BT::BehaviorTreeFactory factory;
  const auto logger = node->get_logger();

  factory.registerBuilder<CheckSupplies>(
    "CheckSupplies",
    [logger](const std::string & name, const BT::NodeConfig & config) {
      return std::make_unique<CheckSupplies>(name, config, logger);
    });

  factory.registerBuilder<CleanBed>(
    "CleanBed",
    [logger](const std::string & name, const BT::NodeConfig & config) {
      return std::make_unique<CleanBed>(name, config, logger);
    });

  factory.registerBuilder<ReplaceLinen>(
    "ReplaceLinen",
    [logger](const std::string & name, const BT::NodeConfig & config) {
      return std::make_unique<ReplaceLinen>(name, config, logger);
    });

  factory.registerBuilder<SelectDuvet>(
    "SelectDuvet",
    [logger](const std::string & name, const BT::NodeConfig & config) {
      return std::make_unique<SelectDuvet>(name, config, logger);
    });

  const auto share_dir =
    ament_index_cpp::get_package_share_directory("hotel_cleaning_bt");

  const auto xml_path = share_dir + "/behavior_trees/hotel_cleaning.xml";

  auto tree = factory.createTreeFromFile(xml_path, blackboard);

  BT::NodeStatus status = BT::NodeStatus::RUNNING;

  while (rclcpp::ok() && status == BT::NodeStatus::RUNNING) {
    status = tree.tickOnce();
    rclcpp::spin_some(node);
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }

  if (status == BT::NodeStatus::SUCCESS) {
    RCLCPP_INFO(logger, "Hotel room cleaning completed");
  } else {
    RCLCPP_ERROR(logger, "Hotel room cleaning failed");
  }

  rclcpp::shutdown();
  return status == BT::NodeStatus::SUCCESS ? 0 : 1;
}
