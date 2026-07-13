cmake_minimum_required(VERSION 3.10)
project(autoware_lidar_preprocessor)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)

add_executable(pointcloud_xyzirc_adapter_node
  src/pointcloud_xyzirc_adapter_node.cpp
)
ament_target_dependencies(pointcloud_xyzirc_adapter_node
  rclcpp
  sensor_msgs
)

install(TARGETS
  pointcloud_xyzirc_adapter_node
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY
  config
  launch
  DESTINATION share/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
