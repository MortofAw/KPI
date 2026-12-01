
cmake_minimum_required(VERSION 3.8)
project(lab2_nodes)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rcl REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(std_msgs REQUIRED)
find_package(rosidl_default_generators REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
  "srv/ResetFilter.srv"
  "action/ProcessArray.action"
)

add_executable(data_filter
  src/data_filter.cpp
)

ament_target_dependencies(data_filter
  rclcpp
  rcl
  std_msgs
)

add_executable(reset_filter_client
  src/reset_filter_client.cpp
)

ament_target_dependencies(reset_filter_client
  rclcpp
  rcl
)

add_executable(array_action_server
  src/array_action_server.cpp
)

ament_target_dependencies(array_action_server
  rclcpp
  rclcpp_action
)

rosidl_get_typesupport_target(cpp_typesupport_target
  ${PROJECT_NAME}
  rosidl_typesupport_cpp
)

target_link_libraries(data_filter
  "${cpp_typesupport_target}"
)

target_link_libraries(reset_filter_client
  "${cpp_typesupport_target}"
)

target_link_libraries(array_action_server
  "${cpp_typesupport_target}"
)

install(TARGETS
  data_filter
  reset_filter_client
  array_action_server
  DESTINATION lib/${PROJECT_NAME}
)

ament_export_dependencies(rosidl_default_runtime)

ament_package()

