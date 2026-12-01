cmake_minimum_required(VERSION 3.8)
project(lab1_nodes)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_components REQUIRED)
find_package(rclcpp_lifecycle REQUIRED)

add_library(my_component SHARED
  src/my_component.cpp
)

target_include_directories(my_component PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

ament_target_dependencies(my_component
  rclcpp
  rclcpp_components
)

rclcpp_components_register_nodes(my_component
  "lab1_nodes::MyComponent"
)

install(TARGETS my_component
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

install(DIRECTORY include/
  DESTINATION include
)
add_executable(lifecycle_nodes
  src/lifecycle_nodes.cpp
)

ament_target_dependencies(lifecycle_nodes
  rclcpp
  rclcpp_lifecycle
)

install(TARGETS lifecycle_nodes
  DESTINATION lib/${PROJECT_NAME}
)
ament_package()
