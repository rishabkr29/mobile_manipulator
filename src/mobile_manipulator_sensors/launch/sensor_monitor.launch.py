#!/usr/bin/env python3

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    # Launch arguments
    use_sim_time_arg = DeclareLaunchArgument(
        'use_sim_time',
        default_value='true',
        description='Use simulation time'
    )

    lidar_timeout_arg = DeclareLaunchArgument(
        'lidar_timeout_seconds',
        default_value='2.0',
        description='LiDAR timeout threshold in seconds'
    )

    imu_timeout_arg = DeclareLaunchArgument(
        'imu_timeout_seconds',
        default_value='2.0',
        description='IMU timeout threshold in seconds'
    )

    # Sensor monitor node
    sensor_monitor_node = Node(
        package='mobile_manipulator_sensors',
        executable='sensor_monitor_node',
        name='sensor_monitor_node',
        output='screen',
        parameters=[{
            'use_sim_time': LaunchConfiguration('use_sim_time'),
            'lidar_timeout_seconds': LaunchConfiguration('lidar_timeout_seconds'),
            'imu_timeout_seconds': LaunchConfiguration('imu_timeout_seconds'),
        }]
    )

    return LaunchDescription([
        use_sim_time_arg,
        lidar_timeout_arg,
        imu_timeout_arg,
        sensor_monitor_node,
    ])



