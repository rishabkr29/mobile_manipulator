#!/usr/bin/env python3
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, ExecuteProcess
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution, Command, TextSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare
from launch.launch_description_sources import PythonLaunchDescriptionSource


def generate_launch_description():
    # Launch arguments
    use_sim_time_arg = DeclareLaunchArgument(
        'use_sim_time',
        default_value='true',
        description='Use simulation time'
    )

    world_file_arg = DeclareLaunchArgument(
        'world_file',
        default_value=PathJoinSubstitution([
            FindPackageShare('mobile_manipulator_description'),
            'worlds',
            'industrial_hospital.world'
        ]),
        description='/home/ros_master/Desktop/my_projects/mobile_manipulator/src/mobile_manipulator_description/worlds'
    )

    # # Start Gazebo with the specified world
    # gazebo_cmd = ExecuteProcess(
    #     cmd=[
    #         'gazebo',
    #         LaunchConfiguration('world_file'),
    #         '--verbose',
    #         '-s', 'libgazebo_ros_factory.so'
    #     ],
    #     output='screen'
    # )

    # Include mobile manipulator Gazebo launch
    mobile_manipulator_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([
            PathJoinSubstitution([
                FindPackageShare('mobile_manipulator_description'),
                'launch',
                'mobile_manipulator_gazebo.launch.py'
            ])
        ]),
        launch_arguments={
            'use_sim_time': LaunchConfiguration('use_sim_time'),
        }.items()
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

    # Sensor monitor node
    sensor_monitor_node = Node(
        package='mobile_manipulator_sensors',
        executable='sensor_monitor_node',
        name='sensor_monitor_node',
        output='screen',
        parameters=[{
            'use_sim_time': LaunchConfiguration('use_sim_time'),
            'lidar_timeout_seconds': 2.0,
            'imu_timeout_seconds': 2.0,
        }]
    )

    return LaunchDescription([
        use_sim_time_arg,
        world_file_arg,
        # gazebo_cmd,                  # starts Gazebo with industrial-style world
        mobile_manipulator_launch,   # spawns robot into that world
        mission_control_node,
        sensor_monitor_node,
    ])



