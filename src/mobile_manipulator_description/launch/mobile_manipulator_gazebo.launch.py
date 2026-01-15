#!/usr/bin/env python3

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, RegisterEventHandler, ExecuteProcess
from launch.event_handlers import OnProcessExit
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution, Command
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():

    use_sim_time = LaunchConfiguration('use_sim_time', default='true')
    world_file = LaunchConfiguration('world_file')


    urdf_file = PathJoinSubstitution([
        FindPackageShare('mobile_manipulator_description'),
        'urdf',
        'mobile_manipulator.urdf.xacro'
    ])

    declare_use_sim_time = DeclareLaunchArgument(
        'use_sim_time',
        default_value='true'
    )

    declare_world_file = DeclareLaunchArgument(
        'world_file',
        default_value=PathJoinSubstitution([
            FindPackageShare('mobile_manipulator_description'),
            'worlds',
            'industrial_hospital.world'
        ])
    )


    urdf_file = PathJoinSubstitution([
        FindPackageShare('mobile_manipulator_description'),
        'urdf',
        'mobile_manipulator.urdf.xacro'
    ])

    # robot_state_publisher = Node(
    #     package='robot_state_publisher',
    #     executable='robot_state_publisher',
    #     parameters=[{
    #         'use_sim_time': use_sim_time,
    #         'robot_description': Command(['xacro ', urdf_file])
    #     }],
    #     output='screen'
    # )
    robot_state_publisher = Node(
    package='robot_state_publisher',
    executable='robot_state_publisher',
    name='robot_state_publisher',
    output='screen',
    parameters=[{
        'use_sim_time': use_sim_time,
        'robot_description': Command([
            'xacro ',
            urdf_file,
            ' turtlebot3_description_path:=',
            PathJoinSubstitution([
                FindPackageShare('turtlebot3_description')
            ]),
            ' mobile_manipulator_description_path:=',
            PathJoinSubstitution([
                FindPackageShare('mobile_manipulator_description')
            ])
        ])
    }]
    )

    gazebo = ExecuteProcess(
        cmd=[
            'gazebo',
            '--verbose',
            world_file,
            '-s', 'libgazebo_ros_factory.so'
        ],
        output='screen'
    )


    spawn_entity = Node(
        package='gazebo_ros',
        executable='spawn_entity.py',
        arguments=[
            '-topic', 'robot_description',
            '-entity', 'mobile_manipulator',
            '-x', '0.0',
            '-y', '0.0',
            '-z', '0.01'
        ],
        output='screen'
    )

    joint_state_broadcaster = Node(
        package='controller_manager',
        executable='spawner',
        arguments=['joint_state_broadcaster', '--controller-manager', '/controller_manager'],
        output='screen'
    )

    arm_controller = Node(
        package='controller_manager',
        executable='spawner',
        arguments=['arm_controller', '--controller-manager', '/controller_manager'],
        output='screen'
    )

    # return LaunchDescription([
    #     declare_use_sim_time,
    #     robot_state_publisher,
    #     spawn_entity,

    #     RegisterEventHandler(
    #         OnProcessExit(
    #             target_action=spawn_entity,
    #             on_exit=[
    #                 joint_state_broadcaster,
    #                 arm_controller
    #             ]
    #         )
    #     )
    # ])
    return LaunchDescription([
        declare_use_sim_time,
        declare_world_file,

        gazebo,
        robot_state_publisher,
        spawn_entity,

        RegisterEventHandler(
            OnProcessExit(
                target_action=spawn_entity,
                on_exit=[
                    joint_state_broadcaster,
                    arm_controller
                ]
            )
        )
    ])
