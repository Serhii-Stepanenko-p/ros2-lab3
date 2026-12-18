cmake_minimum_required(VERSION 3.20)
project(lab3_control)

set(CMAKE_CXX_STANDARD 17)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)

add_executable(p_controller_sim src/p_controller_sim.cpp)
target_include_directories(p_controller_sim PRIVATE include)
target_link_libraries(p_controller_sim PUBLIC rclcpp::rclcpp ${std_msgs_TARGETS})

install(TARGETS p_controller_sim DESTINATION lib/${PROJECT_NAME})
install(PROGRAMS scripts/plot_results.py DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY urdf config launch DESTINATION share/${PROJECT_NAME})

ament_package()
