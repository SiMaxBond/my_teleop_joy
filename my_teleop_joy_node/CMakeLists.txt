cmake_minimum_required(VERSION 3.8)
project(my_teleop_joy_node)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
# uncomment the following section in order to fill in
# further dependencies manually.
# find_package(<dependency> REQUIRED)

find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)

add_executable(controleur src/controleur_tortue.cpp)
ament_target_dependencies(controleur rclcpp sensor_msgs geometry_msgs)

install(TARGETS controleur DESTINATION lib/${PROJECT_NAME})

# rajout pour launch :
install(DIRECTORY
  launch
  DESTINATION share/${PROJECT_NAME}
)

ament_package()

