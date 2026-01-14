#ifndef MOBILE_MANIPULATOR_MISSION_CONTROL__MANIPULATION_CLIENT_HPP_
#define MOBILE_MANIPULATOR_MISSION_CONTROL__MANIPULATION_CLIENT_HPP_

#include <memory>
#include <string>
#include <chrono>
#include "rclcpp/rclcpp.hpp"
#include "trajectory_msgs/msg/joint_trajectory.hpp"
#include "std_msgs/msg/bool.hpp"

namespace mobile_manipulator_mission_control
{

/**
 * @brief Manipulation client for arm control
 * 
 * Handles pick and place actions (mock implementation or MoveIt2-based)
 */
class ManipulationClient
{
public:
  ManipulationClient(rclcpp::Node::SharedPtr node);
  ~ManipulationClient() = default;

  /**
   * @brief Perform pick action
   * @param x Object x coordinate (optional, for future perception integration)
   * @param y Object y coordinate (optional)
   * @param z Object z coordinate (optional)
   * @return true if pick succeeded
   */
  bool pickObject(double x = 0.0, double y = 0.0, double z = 0.0);

  /**
   * @brief Perform place action
   * @param x Place location x coordinate
   * @param y Place location y coordinate
   * @param z Place location z coordinate
   * @return true if place succeeded
   */
  bool placeObject(double x = 0.0, double y = 0.0, double z = 0.0);

  /**
   * @brief Move arm to home position
   */
  bool moveToHome();

  /**
   * @brief Check if manipulation is active
   */
  bool isActive() const { return manipulation_active_; }

  /**
   * @brief Get last error message
   */
  std::string getLastError() const { return last_error_; }

  /**
   * @brief Wait for manipulation to complete
   * @param timeout_seconds Timeout in seconds
   * @return true if manipulation succeeded
   */
  bool waitForCompletion(std::chrono::seconds timeout = std::chrono::seconds(30));

private:
  rclcpp::Node::SharedPtr node_;
  rclcpp::Publisher<trajectory_msgs::msg::JointTrajectory>::SharedPtr arm_trajectory_pub_;
  rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr gripper_pub_;
  bool manipulation_active_;
  std::string last_error_;

  /**
   * @brief Send joint trajectory to arm
   */
  void sendJointTrajectory(const std::vector<double> & joint_positions);

  /**
   * @brief Control gripper
   */
  void controlGripper(bool open);

  /**
   * @brief Generate pick trajectory
   */
  trajectory_msgs::msg::JointTrajectory generatePickTrajectory();

  /**
   * @brief Generate place trajectory
   */
  trajectory_msgs::msg::JointTrajectory generatePlaceTrajectory();

  /**
   * @brief Generate home trajectory
   */
  trajectory_msgs::msg::JointTrajectory generateHomeTrajectory();
};

}  // namespace mobile_manipulator_mission_control

#endif  // MOBILE_MANIPULATOR_MISSION_CONTROL__MANIPULATION_CLIENT_HPP_



