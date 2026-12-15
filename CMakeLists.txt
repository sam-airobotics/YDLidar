cmake_minimum_required(VERSION 3.8)
project(ydlidar)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_srvs REQUIRED)

# ---- Build bundled YDLidar SDK ----
set(YDLIDAR_SDK_DIR ${CMAKE_CURRENT_SOURCE_DIR}/sdk)
list(APPEND CMAKE_MODULE_PATH "${YDLIDAR_SDK_DIR}/cmake")

# SDK version (mirrors YDLidar-SDK/CMakeLists.txt)
set(YDLIDAR_SDK_VERSION_MAJOR 1)
set(YDLIDAR_SDK_VERSION_MINOR 2)
set(YDLIDAR_SDK_VERSION_PATCH 20)
set(YDLIDAR_SDK_VERSION ${YDLIDAR_SDK_VERSION_MAJOR}.${YDLIDAR_SDK_VERSION_MINOR}.${YDLIDAR_SDK_VERSION_PATCH})

include(${YDLIDAR_SDK_DIR}/cmake/common/ydlidar_base.cmake)

set(SDK_SOURCE_DIR "${YDLIDAR_SDK_DIR}")

# generate ydlidar_config.h used by SDK headers
configure_file("${YDLIDAR_SDK_DIR}/ydlidar_config.h.in"
  "${CMAKE_CURRENT_BINARY_DIR}/ydlidar_config.h")

# collect sources/headers via the SDK's cmake macros (silence vendored SDK CMake deprecation notices)
set(_prev_warn_deprecated ${CMAKE_WARN_DEPRECATED})
set(CMAKE_WARN_DEPRECATED OFF)
add_subdirectory(${YDLIDAR_SDK_DIR}/core ${CMAKE_CURRENT_BINARY_DIR}/sdk_core)
add_subdirectory(${YDLIDAR_SDK_DIR}/src ${CMAKE_CURRENT_BINARY_DIR}/sdk_src)
set(CMAKE_WARN_DEPRECATED ${_prev_warn_deprecated})

get_property(SDK_SOURCES GLOBAL PROPERTY YDLIDAR_SOURCES)

# make source paths absolute (macros record them relative to SDK_SOURCE_DIR)
set(SDK_SOURCES_ABS "")
foreach(_s ${SDK_SOURCES})
  if(IS_ABSOLUTE "${_s}")
    list(APPEND SDK_SOURCES_ABS "${_s}")
  else()
    list(APPEND SDK_SOURCES_ABS "${YDLIDAR_SDK_DIR}/${_s}")
  endif()
endforeach()

add_library(ydlidar_sdk STATIC ${SDK_SOURCES_ABS})
target_include_directories(ydlidar_sdk
  SYSTEM PUBLIC
    $<BUILD_INTERFACE:${YDLIDAR_SDK_DIR}>
    $<BUILD_INTERFACE:${YDLIDAR_SDK_DIR}/src>
    $<BUILD_INTERFACE:${YDLIDAR_SDK_DIR}/core>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
)
target_include_directories(ydlidar_sdk PUBLIC
  $<INSTALL_INTERFACE:include>
)

# platform libs required by SDK
if(WIN32)
  target_link_libraries(ydlidar_sdk setupapi Winmm)
else()
  find_package(Threads REQUIRED)
  target_link_libraries(ydlidar_sdk rt pthread Threads::Threads)
endif()

# Suppress warnings from vendored upstream SDK code
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  target_compile_options(ydlidar_sdk PRIVATE -w)
endif()

# ---- ROS 2 driver node ----
add_executable(ydlidar_node src/ydlidar_ros2_driver_node.cpp)
target_include_directories(ydlidar_node PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:include>)
target_compile_features(ydlidar_node PUBLIC c_std_99 cxx_std_17)
ament_target_dependencies(ydlidar_node rclcpp sensor_msgs std_srvs)
target_link_libraries(ydlidar_node ydlidar_sdk)
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  target_compile_options(ydlidar_node PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(ydlidar_client src/ydlidar_ros2_driver_client.cpp)
target_include_directories(ydlidar_client PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:include>)
target_compile_features(ydlidar_client PUBLIC c_std_99 cxx_std_17)
ament_target_dependencies(ydlidar_client rclcpp sensor_msgs std_srvs)
if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  target_compile_options(ydlidar_client PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS ydlidar_node ydlidar_client ydlidar_sdk
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION lib/${PROJECT_NAME})

install(DIRECTORY launch params config
  DESTINATION share/${PROJECT_NAME})

install(PROGRAMS startup/initenv.sh
  DESTINATION share/${PROJECT_NAME}/startup)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
