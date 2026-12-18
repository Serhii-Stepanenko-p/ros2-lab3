cmake_minimum_required(VERSION 3.20)
project(lab3_hotel_robot)

set(CMAKE_CXX_STANDARD 17)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(ament_index_cpp REQUIRED)
find_package(behaviortree_cpp REQUIRED)
find_package(Boost REQUIRED)

if(TARGET behaviortree_cpp::behaviortree_cpp)
  set(BTCPP_TARGET behaviortree_cpp::behaviortree_cpp)
elseif(TARGET BT::behaviortree_cpp)
  set(BTCPP_TARGET BT::behaviortree_cpp)
else()
  set(BTCPP_TARGET ${behaviortree_cpp_TARGETS})
endif()

add_executable(hotel_bt src/hotel_bt.cpp)
target_include_directories(hotel_bt PRIVATE include)
target_link_libraries(hotel_bt PUBLIC
  rclcpp::rclcpp
  ament_index_cpp::ament_index_cpp
  ${BTCPP_TARGET})

add_executable(hotel_fsm src/hotel_fsm.cpp)
target_include_directories(hotel_fsm PRIVATE include ${Boost_INCLUDE_DIRS})
target_link_libraries(hotel_fsm PUBLIC rclcpp::rclcpp)

install(TARGETS hotel_bt hotel_fsm DESTINATION lib/${PROJECT_NAME})
install(DIRECTORY trees DESTINATION share/${PROJECT_NAME})

ament_package()
