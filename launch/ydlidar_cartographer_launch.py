#!/usr/bin/python3

import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.conditions import IfCondition
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    share_dir = get_package_share_directory('ydlidar')
    params_file = LaunchConfiguration('params_file')
    use_rviz = LaunchConfiguration('use_rviz')
    resolution = LaunchConfiguration('resolution')
    publish_period_sec = LaunchConfiguration('publish_period_sec')
    launch_lidar = LaunchConfiguration('launch_lidar')

    use_sim_time = LaunchConfiguration('use_sim_time')

    params_declare = DeclareLaunchArgument(
        'params_file',
        default_value=os.path.join(share_dir, 'params', 'ydlidar.yaml'),
        description='Path to YDLidar ROS2 parameters file.')
    use_sim_time_declare = DeclareLaunchArgument(
        'use_sim_time',
        default_value='false',
        description='Use simulation clock if true.')
    rviz_declare = DeclareLaunchArgument(
        'use_rviz',
        default_value='true',
        description='Launch RViz2 for visualization.')
    resolution_declare = DeclareLaunchArgument(
        'resolution',
        default_value='0.05',
        description='Occupancy grid resolution.')
    publish_period_declare = DeclareLaunchArgument(
        'publish_period_sec',
        default_value='1.0',
        description='Occupancy grid publish period (s).')
    launch_lidar_declare = DeclareLaunchArgument(
        'launch_lidar',
        default_value='true',
        description='Launch ydlidar_launch.py alongside Cartographer (set false if already running).')

    lidar_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(share_dir, 'launch', 'ydlidar_launch.py')),
        launch_arguments={'params_file': params_file}.items(),
        condition=IfCondition(launch_lidar),
    )

    cartographer_node = Node(
        package='cartographer_ros',
        executable='cartographer_node',
        name='cartographer_node',
        output='screen',
        parameters=[{'use_sim_time': use_sim_time}],
        arguments=[
            '-configuration_directory', os.path.join(share_dir, 'config'),
            '-configuration_basename', 'ydlidar_cartographer.lua',
        ],
        remappings=[('scan', '/scan')],
    )

    occupancy_grid_node = Node(
        package='cartographer_ros',
        executable='cartographer_occupancy_grid_node',
        name='cartographer_occupancy_grid_node',
        output='screen',
        parameters=[{'use_sim_time': use_sim_time}],
        arguments=['-resolution', resolution, '-publish_period_sec', publish_period_sec],
    )

    rviz_node = Node(
        package='rviz2',
        executable='rviz2',
        name='rviz2',
        arguments=['-d', os.path.join(share_dir, 'config', 'ydlidar_mapping.rviz')],
        condition=IfCondition(use_rviz),
    )

    return LaunchDescription([
        params_declare,
        rviz_declare,
        resolution_declare,
        publish_period_declare,
        use_sim_time_declare,
        launch_lidar_declare,
        lidar_launch,
        cartographer_node,
        occupancy_grid_node,
        rviz_node,
    ])
