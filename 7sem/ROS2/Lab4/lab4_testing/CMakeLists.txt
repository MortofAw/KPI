cmake_minimum_required(VERSION 3.8)
project(lab4_testing)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)

add_executable(filter_node src/filter_node.cpp)
target_include_directories(filter_node PUBLIC include)
ament_target_dependencies(filter_node rclcpp std_msgs)

install(TARGETS filter_node DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY include/ DESTINATION include)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  find_package(ament_cmake_gmock REQUIRED)
  find_package(GTest REQUIRED)
  find_package(rtest REQUIRED)
  
  # GTest
  ament_add_gtest(test_filter test/test_filter.cpp)
  target_include_directories(test_filter PUBLIC include)
  ament_target_dependencies(test_filter rclcpp std_msgs)
  
  # GMock + rtest
  add_executable(test_battery_monitor
    test/main.cpp
    test/test_battery_monitor.cpp
  )
  
  target_include_directories(test_battery_monitor PUBLIC include)
  ament_target_dependencies(test_battery_monitor rclcpp std_msgs std_srvs)
  
  target_link_libraries(test_battery_monitor
    rtest::publisher_mock
    rtest::subscription_mock
    rtest::timer_mock
  	rtest::service_mock
  )
  
  ament_add_gmock_test(test_battery_monitor)
endif()

ament_package()
