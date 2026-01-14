#ifndef MOBILE_MANIPULATOR_MISSION_CONTROL__NAVIGATION_CLIENT_HPP_
#define MOBILE_MANIPULATOR_MISSION_CONTROL__NAVIGATION_CLIENT_HPP_

#include <memory>
#include <string>
#include <chrono>
#include <thread>
#include <future>
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "nav2_msgs/action/navigate_to_pose.hpp"
#include "geometry_msgs/msg/pose_stamped.hpp"

namespace mobile_manipulator_mission_control
{

/**
 * @brief Navigation client for Nav2 integration
 * 
 * Handles navigation goals and monitors execution
 */
class NavigationClient
{
public:
  using NavigateToPose = nav2_msgs::action::NavigateToPose;
  using GoalHandleNav = rclcpp_action::ClientGoalHandle<NavigateToPose>;

  NavigationClient(rclcpp::Node::SharedPtr node);
  ~NavigationClient() = default;

  /**
   * @brief Send navigation goal
   * @param x Target x coordinate
   * @param y Target y coordinate
   * @param yaw Target yaw orientation
   * @return true if goal was sent successfully
   */
  bool sendGoal(double x, double y, double yaw = 0.0);

  /**
   * @brief Cancel current navigation goal
   */
  void cancelGoal();

  /**
   * @brief Check if navigation is active (goal accepted and executing)
   */
  bool isActive() const { return goal_handle_ != nullptr; }

  /**
   * @brief Check if goal is pending acceptance
   */
  bool isGoalPending() const { return goal_pending_; }

  /**
   * @brief Check if pending goal timed out (should be called periodically)
   * @param timeout_seconds Maximum time to wait for goal acceptance
   * @return true if timeout occurred, false otherwise
   */
  bool checkGoalPendingTimeout(std::chrono::seconds timeout = std::chrono::seconds(5));

  /**
   * @brief Wait for result with timeout
   * @param timeout_seconds Timeout in seconds
   * @return true if navigation succeeded, false if failed or timed out
   */
  bool waitForResult(std::chrono::seconds timeout = std::chrono::seconds(60));

  /**
   * @brief Get last error message
   */
  std::string getLastError() const { return last_error_; }

private:
  rclcpp::Node::SharedPtr node_;
  rclcpp_action::Client<NavigateToPose>::SharedPtr nav_action_client_;
  std::shared_ptr<GoalHandleNav> goal_handle_;
  std::string last_error_;
  bool result_received_;
  bool result_success_;
  std::shared_ptr<std::promise<bool>> result_promise_;
  std::chrono::steady_clock::time_point goal_start_time_;
  bool goal_pending_;
  std::chrono::steady_clock::time_point goal_send_time_;

  /**
   * @brief Goal response callback
   */
  void goalResponseCallback(const GoalHandleNav::SharedPtr & goal_handle);

  /**
   * @brief Feedback callback
   */
  void feedbackCallback(
    GoalHandleNav::SharedPtr,
    const std::shared_ptr<const NavigateToPose::Feedback> feedback);

  /**
   * @brief Result callback
   */
  void resultCallback(const GoalHandleNav::WrappedResult & result);
};

}  // namespace mobile_manipulator_mission_control

#endif  // MOBILE_MANIPULATOR_MISSION_CONTROL__NAVIGATION_CLIENT_HPP_

