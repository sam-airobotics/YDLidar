/*
 *  YDLIDAR SYSTEM
 *  YDLIDAR ROS 2 Node
 *
 *  Copyright 2017 - 2020 EAI TEAM
 *  http://www.eaibot.com
 *
 */

#ifdef _MSC_VER
#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#endif
#endif

#include "src/CYdLidar.h"

#include <math.h>

#include <chrono>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "rclcpp/executors/single_threaded_executor.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"
#include "std_srvs/srv/empty.hpp"

#define ROS2Verision "1.0.2"

int main(int argc, char *argv[]) {
  rclcpp::init(argc, argv);

  auto node = rclcpp::Node::make_shared("ydlidar_ros2_driver_node");

  RCLCPP_INFO(node->get_logger(), "[YDLIDAR INFO] Current ROS Driver Version: %s",
              ((std::string)ROS2Verision).c_str());

  CYdLidar laser;

  std::string str_optvalue = node->declare_parameter<std::string>("port", "/dev/ydlidar");
  laser.setlidaropt(LidarPropSerialPort, str_optvalue.c_str(), str_optvalue.size());

  str_optvalue = node->declare_parameter<std::string>("ignore_array", "");
  laser.setlidaropt(LidarPropIgnoreArray, str_optvalue.c_str(), str_optvalue.size());

  std::string frame_id = node->declare_parameter<std::string>("frame_id", "laser_frame");

  //////////////////////int property/////////////////
  /// lidar baudrate
  int optval = node->declare_parameter<int>("baudrate", 230400);
  laser.setlidaropt(LidarPropSerialBaudrate, &optval, sizeof(int));
  /// tof lidar
  optval = node->declare_parameter<int>("lidar_type", TYPE_TRIANGLE);
  laser.setlidaropt(LidarPropLidarType, &optval, sizeof(int));
  /// device type
  optval = node->declare_parameter<int>("device_type", YDLIDAR_TYPE_SERIAL);
  laser.setlidaropt(LidarPropDeviceType, &optval, sizeof(int));
  /// sample rate
  optval = node->declare_parameter<int>("sample_rate", 9);
  laser.setlidaropt(LidarPropSampleRate, &optval, sizeof(int));
  /// abnormal count
  optval = node->declare_parameter<int>("abnormal_check_count", 4);
  laser.setlidaropt(LidarPropAbnormalCheckCount, &optval, sizeof(int));

  /// Intenstiy bit count
  optval = node->declare_parameter<int>("intensity_bit", 0);
  laser.setlidaropt(LidarPropIntenstiyBit, &optval, sizeof(int));

  //////////////////////bool property/////////////////
  /// fixed angle resolution
  bool b_optvalue = node->declare_parameter<bool>("fixed_resolution", false);
  laser.setlidaropt(LidarPropFixedResolution, &b_optvalue, sizeof(bool));
  /// rotate 180
  b_optvalue = node->declare_parameter<bool>("reversion", true);
  laser.setlidaropt(LidarPropReversion, &b_optvalue, sizeof(bool));
  /// Counterclockwise
  b_optvalue = node->declare_parameter<bool>("inverted", true);
  laser.setlidaropt(LidarPropInverted, &b_optvalue, sizeof(bool));
  b_optvalue = node->declare_parameter<bool>("auto_reconnect", true);
  laser.setlidaropt(LidarPropAutoReconnect, &b_optvalue, sizeof(bool));
  /// one-way communication
  b_optvalue = node->declare_parameter<bool>("isSingleChannel", false);
  laser.setlidaropt(LidarPropSingleChannel, &b_optvalue, sizeof(bool));
  /// intensity
  b_optvalue = node->declare_parameter<bool>("intensity", false);
  laser.setlidaropt(LidarPropIntenstiy, &b_optvalue, sizeof(bool));
  /// Motor DTR
  b_optvalue = node->declare_parameter<bool>("support_motor_dtr", false);
  laser.setlidaropt(LidarPropSupportMotorDtrCtrl, &b_optvalue, sizeof(bool));

  b_optvalue = node->declare_parameter<bool>("debug", false);
  laser.setEnableDebug(b_optvalue);

  //////////////////////float property/////////////////
  /// unit: °
  float f_optvalue = static_cast<float>(node->declare_parameter<double>("angle_max", 180.0));
  laser.setlidaropt(LidarPropMaxAngle, &f_optvalue, sizeof(float));
  f_optvalue = static_cast<float>(node->declare_parameter<double>("angle_min", -180.0));
  laser.setlidaropt(LidarPropMinAngle, &f_optvalue, sizeof(float));
  /// unit: m
  f_optvalue = static_cast<float>(node->declare_parameter<double>("range_max", 64.0));
  laser.setlidaropt(LidarPropMaxRange, &f_optvalue, sizeof(float));
  f_optvalue = static_cast<float>(node->declare_parameter<double>("range_min", 0.1));
  laser.setlidaropt(LidarPropMinRange, &f_optvalue, sizeof(float));
  /// unit: Hz
  f_optvalue = static_cast<float>(node->declare_parameter<double>("frequency", 10.0));
  laser.setlidaropt(LidarPropScanFrequency, &f_optvalue, sizeof(float));

  bool invalid_range_is_inf = node->declare_parameter<bool>("invalid_range_is_inf", false);

  bool ret = laser.initialize();
  if (ret) {
    int i_v = node->declare_parameter<int>("m1_mode", 0);
    laser.setWorkMode(i_v, 0x01);
    i_v = node->declare_parameter<int>("m2_mode", 0);
    laser.setWorkMode(i_v, 0x02);
    i_v = node->declare_parameter<int>("m3_mode", 1);
    laser.setWorkMode(i_v, 0x04);
    ret = laser.turnOn();
  } else {
    RCLCPP_ERROR(node->get_logger(), "%s", laser.DescribeError());
  }

  // Use RELIABLE so slam_toolbox/cartographer (default reliable subscribers) receive scans.
  auto laser_pub = node->create_publisher<sensor_msgs::msg::LaserScan>("scan", rclcpp::QoS(rclcpp::KeepLast(10)).reliable());

  auto stop_scan_service =
    [&laser](
      const std::shared_ptr<std_srvs::srv::Empty::Request> /*req*/,
      std::shared_ptr<std_srvs::srv::Empty::Response> /*response*/) -> void
    {
      laser.turnOff();
    };

  auto stop_service = node->create_service<std_srvs::srv::Empty>("stop_scan", stop_scan_service);

  auto start_scan_service =
    [&laser](
      const std::shared_ptr<std_srvs::srv::Empty::Request> /*req*/,
      std::shared_ptr<std_srvs::srv::Empty::Response> /*response*/) -> void
    {
      laser.turnOn();
    };

  auto start_service = node->create_service<std_srvs::srv::Empty>("start_scan", start_scan_service);

  rclcpp::WallRate loop_rate(20);
  rclcpp::executors::SingleThreadedExecutor executor;
  executor.add_node(node);

  while (ret && rclcpp::ok()) {
    LaserScan scan;
    if (laser.doProcessSimple(scan)) {
      auto scan_msg = std::make_shared<sensor_msgs::msg::LaserScan>();

      // Use node clock for TF compatibility (avoid mismatched/zero SDK timestamps).
      scan_msg->header.stamp = node->get_clock()->now();
      (void)scan.stamp;
      scan_msg->header.frame_id = frame_id;
      scan_msg->angle_min = scan.config.min_angle;
      scan_msg->angle_max = scan.config.max_angle;
      scan_msg->angle_increment = scan.config.angle_increment;
      scan_msg->scan_time = scan.config.scan_time;
      scan_msg->time_increment = scan.config.time_increment;
      scan_msg->range_min = scan.config.min_range;
      scan_msg->range_max = scan.config.max_range;

      if (scan_msg->angle_increment == 0.0f) {
        RCLCPP_WARN_THROTTLE(node->get_logger(), *node->get_clock(), 2000,
                             "Invalid scan: angle_increment is 0");
        executor.spin_some();
        loop_rate.sleep();
        continue;
      }

      int size = static_cast<int>(std::ceil(
          (scan.config.max_angle - scan.config.min_angle) / scan.config.angle_increment)) + 1;
      if (size <= 0) {
        RCLCPP_WARN_THROTTLE(node->get_logger(), *node->get_clock(), 2000,
                             "Invalid scan size: %d", size);
        executor.spin_some();
        loop_rate.sleep();
        continue;
      }

      const float invalid_value = invalid_range_is_inf ? std::numeric_limits<float>::infinity() : 0.0f;
      scan_msg->ranges.assign(size, invalid_value);
      scan_msg->intensities.assign(size, 0.0f);

      // Ensure timing fields are sane (some SLAM backends require non-zero time_increment).
      if (scan_msg->scan_time <= 0.0f) {
        float freq = (f_optvalue > 0.0f) ? f_optvalue : 10.0f;
        scan_msg->scan_time = 1.0f / freq;
      }
      if (scan_msg->time_increment <= 0.0f && size > 1) {
        scan_msg->time_increment = scan_msg->scan_time / static_cast<float>(size);
      }

      for (size_t i = 0; i < scan.points.size(); i++) {
        const float angle = scan.points[i].angle;
        const float range = scan.points[i].range;
        if (!std::isfinite(angle) || !std::isfinite(range)) {
          continue;
        }
        int index = static_cast<int>(std::floor(
            (angle - scan.config.min_angle) / scan.config.angle_increment + 0.5f));
        if (index >= 0 && index < size) {
          if (range >= scan.config.min_range && range <= scan.config.max_range) {
            scan_msg->ranges[index] = range;
            scan_msg->intensities[index] = scan.points[i].intensity;
          } else {
            scan_msg->ranges[index] = invalid_value;
            scan_msg->intensities[index] = 0.0f;
          }
        }
      }
      laser_pub->publish(*scan_msg);
    } else {
      RCLCPP_ERROR_THROTTLE(node->get_logger(), *node->get_clock(), 2000, "Failed to get scan");
    }
    if (!rclcpp::ok()) {
      break;
    }
    executor.spin_some();
    loop_rate.sleep();
  }

  RCLCPP_INFO(node->get_logger(), "[YDLIDAR INFO] Now YDLIDAR is stopping .......");
  laser.turnOff();
  laser.disconnecting();
  rclcpp::shutdown();

  return 0;
}
