cmake_minimum_required(VERSION 3.8)
project(hotel_cleaning_smacc2)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(smacc2 REQUIRED)
find_package(cl_ros2_timer REQUIRED)
find_package(cl_keyboard REQUIRED)
find_package(sr_event_countdown REQUIRED)

add_executable(hotel_cleaning_node src/main.cpp)
target_include_directories(hotel_cleaning_node PRIVATE include)

ament_target_dependencies(hotel_cleaning_node
  rclcpp
  smacc2
  cl_ros2_timer
  cl_keyboard
  sr_event_countdown
  )

install(DIRECTORY include/ DESTINATION include)
install(TARGETS
  hotel_cleaning_node
  DESTINATION lib/${PROJECT_NAME}
)

ament_package()
