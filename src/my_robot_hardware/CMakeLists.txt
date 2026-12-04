cmake_minimum_required(VERSION 3.8)
project(my_robot_hardware)

find_package(ament_cmake REQUIRED)
find_package(hardware_interface REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_lifecycle REQUIRED)
find_package(dynamixel_sdk REQUIRED)

add_library(${PROJECT_NAME} SHARED src/mobile_base_hardware_interface.cpp)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_17)
target_include_directories(${PROJECT_NAME} PRIVATE include)
ament_target_dependencies(${PROJECT_NAME} hardware_interface rclcpp rclcpp_lifecycle dynamixel_sdk)

install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib)

ament_package()
