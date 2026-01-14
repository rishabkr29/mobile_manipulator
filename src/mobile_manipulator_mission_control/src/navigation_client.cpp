#include "mobile_manipulator_mission_control/navigation_client.hpp"
#include <tf2_geometry_msgs/tf2_geometry_msgs.hpp>
#include <tf2/LinearMath/Quaternion.h>

namespace mobile_manipulator_mission_control
{

NavigationClient::NavigationClient(rclcpp::Node::SharedPtr node)
: node_(node), goal_handle_(nullptr), result_received_(false), result_success_(false),
  goal_start_time_(std::chrono::steady_clock::now()), goal_pending_(false),
  goal_send_time_(std::chrono::steady_clock::now())
{
  nav_action_client_ = rclcpp_action::create_client<NavigateToPose>(
    node_, "navigate_to_pose");

  // Wait for action server
  if (!nav_action_client_->wait_for_action_server(std::chrono::seconds(5))) {
    RCLCPP_WARN(node_->get_logger(), "Navigation action server not available");
  }
}

bool NavigationClient::sendGoal(double x, double y, double yaw)
{
  // Check if action server is available (non-blocking check)
  if (!nav_action_client_->wait_for_action_server(std::chrono::milliseconds(100))) {
    last_error_ = "Navigation action server not available";
    return false;
  }

  // If already have a goal, cancel it first
  if (goal_handle_ != nullptr || goal_pending_) {
    cancelGoal();
  }

  auto goal_msg = NavigateToPose::Goal();
  goal_msg.pose.header.frame_id = "map";
  goal_msg.pose.header.stamp = node_->now();
  goal_msg.pose.pose.position.x = x;
  goal_msg.pose.pose.position.y = y;
  goal_msg.pose.pose.position.z = 0.0;

  // Convert yaw to quaternion
  tf2::Quaternion q;
  q.setRPY(0, 0, yaw);
  goal_msg.pose.pose.orientation = tf2::toMsg(q);

  auto send_goal_options = rclcpp_action::Client<NavigateToPose>::SendGoalOptions();
  send_goal_options.goal_response_callback =
    std::bind(&NavigationClient::goalResponseCallback, this, std::placeholders::_1);
  send_goal_options.feedback_callback =
    std::bind(&NavigationClient::feedbackCallback, this, std::placeholders::_1, std::placeholders::_2);
  send_goal_options.result_callback =
    std::bind(&NavigationClient::resultCallback, this, std::placeholders::_1);

  // Send goal asynchronously (non-blocking)
  nav_action_client_->async_send_goal(goal_msg, send_goal_options);

  // Mark goal as pending - will be accepted/rejected in callback
  goal_pending_ = true;
  goal_send_time_ = std::chrono::steady_clock::now();
  goal_handle_ = nullptr;
  result_received_ = false;
  result_success_ = false;
  result_promise_.reset();
  last_error_ = "";

  RCLCPP_INFO(node_->get_logger(), "Navigation goal sent, waiting for acceptance...");
  return true;
}

void NavigationClient::cancelGoal()
{
  if (goal_handle_ != nullptr) {
    nav_action_client_->async_cancel_goal(goal_handle_);
  }
  goal_handle_ = nullptr;
  goal_pending_ = false;
  result_received_ = false;
  result_promise_.reset();
}

bool NavigationClient::checkGoalPendingTimeout(std::chrono::seconds timeout)
{
  if (!goal_pending_) {
    return false;
  }

  auto elapsed = std::chrono::steady_clock::now() - goal_send_time_;
  if (elapsed > timeout) {
    RCLCPP_WARN(node_->get_logger(), "Navigation goal acceptance timeout after %ld seconds",
      timeout.count());
    last_error_ = "Goal acceptance timeout";
    goal_pending_ = false;
    goal_handle_ = nullptr;
    return true;
  }

  return false;
}

bool NavigationClient::waitForResult(std::chrono::seconds timeout)
{
  if (goal_handle_ == nullptr) {
    return false;
  }

  // Non-blocking check: just return current status
  // The control loop will call this repeatedly, and callbacks will be processed
  // by the main executor between timer callbacks
  if (result_received_) {
    bool success = result_success_;
    // Reset for next goal
    result_received_ = false;
    result_success_ = false;
    result_promise_.reset();
    goal_handle_ = nullptr;
    return success;
  }

  // Check timeout (non-blocking)
  auto elapsed = std::chrono::steady_clock::now() - goal_start_time_;
  if (elapsed > timeout) {
    last_error_ = "Navigation timeout";
    cancelGoal();
    result_promise_.reset();
    goal_handle_ = nullptr;
    return false;
  }

  // Result not ready yet - will check again on next control loop iteration
  return false;
}

void NavigationClient::goalResponseCallback(const GoalHandleNav::SharedPtr & goal_handle)
{
  goal_pending_ = false;
  
  if (!goal_handle) {
    RCLCPP_ERROR(node_->get_logger(), "Goal was rejected by navigation server");
    last_error_ = "Goal was rejected";
    goal_handle_ = nullptr;
  } else {
    RCLCPP_INFO(node_->get_logger(), "Goal accepted by navigation server");
    goal_handle_ = goal_handle;
    goal_start_time_ = std::chrono::steady_clock::now();
  }
}

void NavigationClient::feedbackCallback(
  GoalHandleNav::SharedPtr,
  const std::shared_ptr<const NavigateToPose::Feedback> feedback)
{
  RCLCPP_DEBUG(node_->get_logger(), "Navigation feedback: distance remaining = %.2f",
    feedback->distance_remaining);
}

void NavigationClient::resultCallback(const GoalHandleNav::WrappedResult & result)
{
  result_received_ = true;
  
  switch (result.code) {
    case rclcpp_action::ResultCode::SUCCEEDED:
      RCLCPP_INFO(node_->get_logger(), "Navigation goal succeeded");
      result_success_ = true;
      break;
    case rclcpp_action::ResultCode::ABORTED:
      RCLCPP_ERROR(node_->get_logger(), "Navigation goal was aborted");
      result_success_ = false;
      last_error_ = "Navigation aborted";
      break;
    case rclcpp_action::ResultCode::CANCELED:
      RCLCPP_WARN(node_->get_logger(), "Navigation goal was canceled");
      result_success_ = false;
      last_error_ = "Navigation canceled";
      break;
    default:
      RCLCPP_ERROR(node_->get_logger(), "Unknown navigation result code");
      result_success_ = false;
      last_error_ = "Unknown navigation error";
      break;
  }

  goal_handle_ = nullptr;

  // Notify waiting thread
  if (result_promise_) {
    result_promise_->set_value(result_success_);
    result_promise_.reset();
  }
}

}  // namespace mobile_manipulator_mission_control

