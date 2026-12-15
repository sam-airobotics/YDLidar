#!/usr/bin/python3

from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    # Minimal launch with default in-code parameters (no params file).
    return LaunchDescription([
        Node(
            package='ydlidar',
            executable='ydlidar_node',
            name='ydlidar_ros2_driver_node',
            output='screen',
            emulate_tty=True,
        ),
        Node(
            package='tf2_ros',
            executable='static_transform_publisher',
            name='static_tf_pub_laser',
            arguments=['--x', '0', '--y', '0', '--z', '0.02',
                       '--roll', '0', '--pitch', '0', '--yaw', '0',
                       '--frame-id', 'base_link', '--child-frame-id', 'laser_frame'],
        ),
    ])
