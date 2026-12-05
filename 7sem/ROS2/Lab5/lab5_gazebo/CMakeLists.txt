cmake_minimum_required(VERSION 3.8)
project(lab5_gazebo)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(nav_msgs REQUIRED)

install(
  DIRECTORY urdf launch config worlds
  DESTINATION share/${PROJECT_NAME}
)

add_executable(motion_test src/motion_test.cpp)

ament_target_dependencies(motion_test
  rclcpp
  geometry_msgs
  nav_msgs
)

install(TARGETS
  motion_test
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()

