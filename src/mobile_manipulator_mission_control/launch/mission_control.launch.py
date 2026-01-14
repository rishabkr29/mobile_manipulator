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

    # Mission control node
    mission_control_node = Node(
        package='mobile_manipulator_mission_control',
        executable='mission_control_node',
        name='mission_control_node',
        output='screen',
        parameters=[{
            'use_sim_time': LaunchConfiguration('use_sim_time'),
            'place_location.x': 2.0,
            'place_location.y': 2.0,
        }]
    )

    return LaunchDescription([
        use_sim_time_arg,
        mission_control_node,
    ])



