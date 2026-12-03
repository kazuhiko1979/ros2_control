cmake_minimum_required(VERSION 3.8)
project(dxl_test)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(dynamixel_sdk REQUIRED)

add_executable(test_motors src/test_motors.cpp)
target_compile_features(test_motors PRIVATE cxx_std_17)
target_include_directories(test_motors PRIVATE include)
ament_target_dependencies(test_motors rclcpp dynamixel_sdk)

install(TARGETS test_motors DESTINATION lib/${PROJECT_NAME})

ament_package()
