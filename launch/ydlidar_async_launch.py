#!/usr/bin/python3

import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.conditions import IfCondition
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import LifecycleNode, Node


def generate_launch_description():
    share_dir = get_package_share_directory('ydlidar')
    params_file = LaunchConfiguration('params_file')
    slam_params_file = LaunchConfiguration('slam_params_file')
    use_rviz = LaunchConfiguration('use_rviz')
    publish_odom_tf = LaunchConfiguration('publish_odom_tf')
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
    slam_params_declare = DeclareLaunchArgument(
        'slam_params_file',
        default_value=os.path.join(share_dir, 'params', 'mapper_params_online_async.yaml'),
        description='Path to slam_toolbox parameters file.')
    rviz_declare = DeclareLaunchArgument(
        'use_rviz',
        default_value='true',
        description='Launch RViz2 for visualization.')
    odom_tf_declare = DeclareLaunchArgument(
        'publish_odom_tf',
        default_value='true',
        description='Publish static identity odom->base_link TF (for lidar-only mapping without odometry).')
    launch_lidar_declare = DeclareLaunchArgument(
        'launch_lidar',
        default_value='true',
        description='Launch ydlidar_launch.py alongside slam_toolbox (set false if already running).')

    lidar_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(os.path.join(share_dir, 'launch', 'ydlidar_launch.py')),
        launch_arguments={'params_file': params_file}.items(),
        condition=IfCondition(launch_lidar),
    )

    # For a handheld/lidar-only setup with no wheel odometry, provide identity odom->base_link.
    odom_tf_node = Node(
        package='tf2_ros',
        executable='static_transform_publisher',
        name='static_tf_pub_odom',
        arguments=['0', '0', '0', '0', '0', '0', 'odom', 'base_link'],
        condition=IfCondition(publish_odom_tf),
    )

    slam_node = LifecycleNode(
        package='slam_toolbox',
        executable='async_slam_toolbox_node',
        name='slam_toolbox',
        namespace='/',
        autostart=True,
        output='screen',
        parameters=[slam_params_file, {'use_sim_time': use_sim_time}],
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
        slam_params_declare,
        rviz_declare,
        odom_tf_declare,
        use_sim_time_declare,
        launch_lidar_declare,
        lidar_launch,
        odom_tf_node,
        slam_node,
        rviz_node,
    ])
