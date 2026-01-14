#!/usr/bin/env python3

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, ExecuteProcess
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution, Command
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    # Launch configuration variables
    use_sim_time = LaunchConfiguration('use_sim_time', default='true')
    x_pose = LaunchConfiguration('x_pose', default='0.0')
    y_pose = LaunchConfiguration('y_pose', default='0.0')
    z_pose = LaunchConfiguration('z_pose', default='0.0')
    
    # URDF file path
    urdf_file_path = PathJoinSubstitution([
        FindPackageShare('mobile_manipulator_description'),
        'urdf',
        'mobile_manipulator.urdf.xacro'
    ])
    
    # Package share paths for xacro arguments
    turtlebot3_description_path = PathJoinSubstitution([
        FindPackageShare('turtlebot3_description')
    ])
    
    mobile_manipulator_description_path = PathJoinSubstitution([
        FindPackageShare('mobile_manipulator_description')
    ])
    
    # Declare launch arguments
    declare_use_sim_time_cmd = DeclareLaunchArgument(
        'use_sim_time',
        default_value='true',
        description='Use simulation (Gazebo) clock if true')
    
    # Robot state publisher
    robot_state_publisher_cmd = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        name='robot_state_publisher',
        output='screen',
        parameters=[{
            'use_sim_time': use_sim_time,
            'robot_description': Command([
                'xacro ',
                urdf_file_path,
                ' turtlebot3_description_path:=', turtlebot3_description_path,
                ' mobile_manipulator_description_path:=', mobile_manipulator_description_path
            ])
        }]
    )
    
    # Joint state publisher
    joint_state_publisher_cmd = Node(
        package='joint_state_publisher',
        executable='joint_state_publisher',
        name='joint_state_publisher',
        output='screen',
        parameters=[{'use_sim_time': use_sim_time}]
    )
    
    # Spawn robot in Gazebo (expects Gazebo / world to already be running,
    # e.g. from aws_robomaker_hospital_world or another world launch)
    spawn_entity_cmd = Node(
        package='gazebo_ros',
        executable='spawn_entity.py',
        arguments=[
            '-topic', 'robot_description',
            '-entity', 'mobile_manipulator',
            '-x', x_pose,
            '-y', y_pose,
            '-z', z_pose
        ],
        output='screen'
    )

    # Delete existing entity if present (prevents spawn failure if entity already exists)
    delete_entity_cmd = ExecuteProcess(
        cmd=[
            'python3',
            '/home/ros_master/Desktop/my_projects/mobile_manipulator/src/mobile_manipulator_description/scripts/delete_entity_if_exists.py'
        ],
        output='screen'
    )
    
    # Create the launch description and populate
    ld = LaunchDescription()
    
    # Add the commands to the launch description
    ld.add_action(declare_use_sim_time_cmd)
    ld.add_action(robot_state_publisher_cmd)
    ld.add_action(joint_state_publisher_cmd)
    ld.add_action(delete_entity_cmd)
    ld.add_action(spawn_entity_cmd)
    
    return ld
