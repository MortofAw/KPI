cmake_minimum_required(VERSION 3.8)
project(hotel_cleaning_bt)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(ament_index_cpp REQUIRED)
find_package(behaviortree_cpp REQUIRED)

add_executable(hotel_cleaning_node src/main.cpp)

ament_target_dependencies(hotel_cleaning_node
  rclcpp
  ament_index_cpp
)

target_link_libraries(hotel_cleaning_node
  behaviortree_cpp::behaviortree_cpp
)

install(TARGETS hotel_cleaning_node
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY behavior_trees
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
