#include "mobile_manipulator_mission_control/manipulation_client.hpp"
#include <chrono>
#include <thread>

namespace mobile_manipulator_mission_control
{

ManipulationClient::ManipulationClient(rclcpp::Node::SharedPtr node)
: node_(node), manipulation_active_(false)
{
  arm_trajectory_pub_ = node_->create_publisher<trajectory_msgs::msg::JointTrajectory>(
    "/arm_controller/joint_trajectory", 10);
  
  gripper_pub_ = node_->create_publisher<std_msgs::msg::Bool>(
    "/gripper_control", 10);
}

bool ManipulationClient::pickObject(double x, double y, double z)
{
  RCLCPP_INFO(node_->get_logger(), "Starting pick action");
  manipulation_active_ = true;
  last_error_ = "";

  try {
    // Move to pre-pick position
    std::vector<double> pre_pick_positions = {0.0, 0.5, -0.5, 0.0, 0.5, 0.0};
    sendJointTrajectory(pre_pick_positions);
    
    if (!waitForCompletion(std::chrono::seconds(10))) {
      last_error_ = "Failed to reach pre-pick position";
      manipulation_active_ = false;
      return false;
    }

    // Move to pick position
    std::vector<double> pick_positions = {0.0, 0.8, -0.8, 0.0, 0.5, 0.0};
    sendJointTrajectory(pick_positions);
    
    if (!waitForCompletion(std::chrono::seconds(10))) {
      last_error_ = "Failed to reach pick position";
      manipulation_active_ = false;
      return false;
    }

    // Close gripper
    controlGripper(false);  // false = close
    std::this_thread::sleep_for(std::chrono::seconds(2));

    // Lift object
    std::vector<double> lift_positions = {0.0, 0.5, -0.5, 0.0, 0.5, 0.0};
    sendJointTrajectory(lift_positions);
    
    if (!waitForCompletion(std::chrono::seconds(10))) {
      last_error_ = "Failed to lift object";
      manipulation_active_ = false;
      return false;
    }

    manipulation_active_ = false;
    RCLCPP_INFO(node_->get_logger(), "Pick action completed successfully");
    return true;
  } catch (const std::exception & e) {
    last_error_ = std::string("Pick action exception: ") + e.what();
    manipulation_active_ = false;
    return false;
  }
}

bool ManipulationClient::placeObject(double x, double y, double z)
{
  RCLCPP_INFO(node_->get_logger(), "Starting place action");
  manipulation_active_ = true;
  last_error_ = "";

  try {
    // Move to pre-place position
    std::vector<double> pre_place_positions = {0.0, 0.5, -0.5, 0.0, 0.5, 0.0};
    sendJointTrajectory(pre_place_positions);
    
    if (!waitForCompletion(std::chrono::seconds(10))) {
      last_error_ = "Failed to reach pre-place position";
      manipulation_active_ = false;
      return false;
    }

    // Move to place position
    std::vector<double> place_positions = {0.0, 0.8, -0.8, 0.0, 0.5, 0.0};
    sendJointTrajectory(place_positions);
    
    if (!waitForCompletion(std::chrono::seconds(10))) {
      last_error_ = "Failed to reach place position";
      manipulation_active_ = false;
      return false;
    }

    // Open gripper
    controlGripper(true);  // true = open
    std::this_thread::sleep_for(std::chrono::seconds(2));

    // Retract arm
    std::vector<double> retract_positions = {0.0, 0.3, -0.3, 0.0, 0.3, 0.0};
    sendJointTrajectory(retract_positions);
    
    if (!waitForCompletion(std::chrono::seconds(10))) {
      last_error_ = "Failed to retract arm";
      manipulation_active_ = false;
      return false;
    }

    manipulation_active_ = false;
    RCLCPP_INFO(node_->get_logger(), "Place action completed successfully");
    return true;
  } catch (const std::exception & e) {
    last_error_ = std::string("Place action exception: ") + e.what();
    manipulation_active_ = false;
    return false;
  }
}

bool ManipulationClient::moveToHome()
{
  RCLCPP_INFO(node_->get_logger(), "Moving arm to home position");
  manipulation_active_ = true;
  last_error_ = "";

  try {
    std::vector<double> home_positions = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    sendJointTrajectory(home_positions);
    
    bool success = waitForCompletion(std::chrono::seconds(15));
    manipulation_active_ = false;
    return success;
  } catch (const std::exception & e) {
    last_error_ = std::string("Home movement exception: ") + e.what();
    manipulation_active_ = false;
    return false;
  }
}

bool ManipulationClient::waitForCompletion(std::chrono::seconds timeout)
{
  // In a real implementation, this would wait for joint state feedback
  // For now, we simulate with a sleep
  std::this_thread::sleep_for(std::chrono::seconds(3));
  return true;
}

void ManipulationClient::sendJointTrajectory(const std::vector<double> & joint_positions)
{
  if (joint_positions.size() != 6) {
    RCLCPP_ERROR(node_->get_logger(), "Invalid joint positions size: expected 6");
    return;
  }

  trajectory_msgs::msg::JointTrajectory trajectory;
  trajectory.header.stamp = node_->now();
  trajectory.header.frame_id = "base_link";
  
  trajectory.joint_names = {"joint1", "joint2", "joint3", "joint4", "joint5", "joint6"};
  
  trajectory_msgs::msg::JointTrajectoryPoint point;
  point.positions = joint_positions;
  point.velocities.resize(6, 0.0);
  point.accelerations.resize(6, 0.0);
  point.time_from_start.sec = 5;
  point.time_from_start.nanosec = 0;
  
  trajectory.points.push_back(point);
  
  arm_trajectory_pub_->publish(trajectory);
  RCLCPP_DEBUG(node_->get_logger(), "Published joint trajectory");
}

void ManipulationClient::controlGripper(bool open)
{
  std_msgs::msg::Bool gripper_cmd;
  gripper_cmd.data = open;
  gripper_pub_->publish(gripper_cmd);
  RCLCPP_DEBUG(node_->get_logger(), "Gripper command: %s", open ? "open" : "close");
}

trajectory_msgs::msg::JointTrajectory ManipulationClient::generatePickTrajectory()
{
  trajectory_msgs::msg::JointTrajectory trajectory;
  trajectory.header.stamp = node_->now();
  trajectory.header.frame_id = "base_link";
  trajectory.joint_names = {"joint1", "joint2", "joint3", "joint4", "joint5", "joint6"};
  return trajectory;
}

trajectory_msgs::msg::JointTrajectory ManipulationClient::generatePlaceTrajectory()
{
  trajectory_msgs::msg::JointTrajectory trajectory;
  trajectory.header.stamp = node_->now();
  trajectory.header.frame_id = "base_link";
  trajectory.joint_names = {"joint1", "joint2", "joint3", "joint4", "joint5", "joint6"};
  return trajectory;
}

trajectory_msgs::msg::JointTrajectory ManipulationClient::generateHomeTrajectory()
{
  trajectory_msgs::msg::JointTrajectory trajectory;
  trajectory.header.stamp = node_->now();
  trajectory.header.frame_id = "base_link";
  trajectory.joint_names = {"joint1", "joint2", "joint3", "joint4", "joint5", "joint6"};
  return trajectory;
}

}  // namespace mobile_manipulator_mission_control



