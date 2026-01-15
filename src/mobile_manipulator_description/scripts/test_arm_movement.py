#!/usr/bin/env python3
"""
Simple test script to command the arm joints
"""

import rclpy
from rclpy.action import ActionClient
from control_msgs.action import FollowJointTrajectory
from trajectory_msgs.msg import JointTrajectory, JointTrajectoryPoint
from rclpy.node import Node
import time


class ArmCommandTest(Node):
    def __init__(self):
        super().__init__('arm_command_test')
        self._action_client = ActionClient(
            self,
            FollowJointTrajectory,
            '/arm_controller/follow_joint_trajectory'
        )
        self.joints = ['joint1', 'joint2', 'joint3', 'joint4', 'joint5', 'joint6', 'gripper_joint']

    def send_joint_trajectory(self, positions, duration=2.0):
        """Send a joint trajectory command"""
        goal_msg = FollowJointTrajectory.Goal()
        goal_msg.trajectory = JointTrajectory()
        goal_msg.trajectory.joint_names = self.joints
        
        # Create trajectory point with target positions
        point = JointTrajectoryPoint()
        point.positions = positions
        point.time_from_start.sec = int(duration)
        point.time_from_start.nanosec = int((duration % 1) * 1e9)
        
        goal_msg.trajectory.points.append(point)
        
        self._action_client.wait_for_server()
        return self._action_client.send_goal_async(goal_msg)

    def test_movement(self):
        """Test arm movement"""
        self.get_logger().info("Testing arm movement...")
        
        # Test 1: Move joint1 to 0.5 radians
        self.get_logger().info("Test 1: Moving joint1 to 0.5 rad")
        positions = [0.5, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0]
        self.send_joint_trajectory(positions)
        time.sleep(3)
        
        # Test 2: Move multiple joints
        self.get_logger().info("Test 2: Moving multiple joints")
        positions = [0.5, 0.3, -0.3, 0.0, 0.0, 0.0, 0.0]
        self.send_joint_trajectory(positions)
        time.sleep(3)
        
        # Test 3: Return to home
        self.get_logger().info("Test 3: Returning to home position")
        positions = [0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0]
        self.send_joint_trajectory(positions)
        time.sleep(3)
        
        self.get_logger().info("Tests completed!")


def main(args=None):
    rclpy.init(args=args)
    arm_test = ArmCommandTest()
    
    try:
        arm_test.test_movement()
    except KeyboardInterrupt:
        pass
    finally:
        arm_test.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()
