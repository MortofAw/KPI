cmake_minimum_required(VERSION 3.8)
project(lab3_control)

find_package(ament_cmake REQUIRED)

install(
  DIRECTORY urdf config launch
  DESTINATION share/${PROJECT_NAME}
)
install(
  PROGRAMS scripts/delay_controller_sim.py
  DESTINATION lib/${PROJECT_NAME}
)
ament_package()

