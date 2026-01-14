#include "mobile_manipulator_mission_control/state_machine.hpp"
#include "mobile_manipulator_mission_control/navigation_client.hpp"
#include "mobile_manipulator_mission_control/manipulation_client.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/bool.hpp"
#include "std_msgs/msg/string.hpp"
#include "geometry_msgs/msg/pose_stamped.hpp"
#include <chrono>
#include <thread>

using namespace std::chrono_literals;
using namespace mobile_manipulator_mission_control;
using MissionState = mobile_manipulator_mission_control::MissionState;

class MissionControlNode : public rclcpp::Node
{
public:
  MissionControlNode()
  : Node("mission_control_node"),
    state_machine_(),
    nav_client_(std::shared_ptr<rclcpp::Node>(this, [](auto *) {})),
    manip_client_(std::shared_ptr<rclcpp::Node>(this, [](auto *) {})),
    sensor_timeout_count_(0),
    emergency_stop_active_(false)
  {
    // Publishers
    status_pub_ = this->create_publisher<std_msgs::msg::String>("mission_status", 10);
    
    // Subscribers
    emergency_stop_sub_ = this->create_subscription<std_msgs::msg::Bool>(
      "emergency_stop", 10,
      std::bind(&MissionControlNode::emergencyStopCallback, this, std::placeholders::_1));
    
    sensor_timeout_sub_ = this->create_subscription<std_msgs::msg::Bool>(
      "sensor_timeout", 10,
      std::bind(&MissionControlNode::sensorTimeoutCallback, this, std::placeholders::_1));
    
    // Subscriber to start mission (using PoseStamped for pickup, place will be set via parameter)
    start_mission_sub_ = this->create_subscription<geometry_msgs::msg::PoseStamped>(
      "start_mission", 10,
      std::bind(&MissionControlNode::startMissionCallback, this, std::placeholders::_1));

    // Main control loop timer
    control_timer_ = this->create_wall_timer(
      500ms, std::bind(&MissionControlNode::controlLoop, this));

    RCLCPP_INFO(this->get_logger(), "Mission Control Node started");
  }

private:
  // Member variables
  StateMachine state_machine_;
  NavigationClient nav_client_;
  ManipulationClient manip_client_;

  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr status_pub_;
  rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr emergency_stop_sub_;
  rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr sensor_timeout_sub_;
  rclcpp::Subscription<geometry_msgs::msg::PoseStamped>::SharedPtr start_mission_sub_;
  rclcpp::TimerBase::SharedPtr control_timer_;

  int sensor_timeout_count_;
  bool emergency_stop_active_;

  // Member functions
  void controlLoop()
  {
    // Publish current status
    publishStatus();

    // Handle emergency stop
    if (emergency_stop_active_) {
      if (state_machine_.getCurrentState() != MissionState::EMERGENCY_STOP) {
        state_machine_.emergencyStop();
        nav_client_.cancelGoal();
        RCLCPP_WARN(this->get_logger(), "EMERGENCY STOP ACTIVATED");
      }
      return;
    }

    // Check for sensor timeout
    if (sensor_timeout_count_ > 0) {
      RCLCPP_WARN(this->get_logger(), "Sensor timeout detected, entering recovery");
      handleSensorTimeout();
      sensor_timeout_count_ = 0;
    }

    // Execute state machine logic
    MissionState current_state = state_machine_.getCurrentState();

    switch (current_state) {
      case MissionState::IDLE:
        // Waiting for mission start
        break;

      case MissionState::NAVIGATING_TO_PICKUP:
        handleNavigatingToPickup();
        break;

      case MissionState::PICKING_OBJECT:
        handlePickingObject();
        break;

      case MissionState::NAVIGATING_TO_PLACE:
        handleNavigatingToPlace();
        break;

      case MissionState::PLACING_OBJECT:
        handlePlacingObject();
        break;

      case MissionState::RETURNING_TO_IDLE:
        handleReturningToIdle();
        break;

      case MissionState::ERROR:
        handleError();
        break;

      case MissionState::EMERGENCY_STOP:
        // Wait for reset
        break;

      case MissionState::RECOVERING:
        handleRecovering();
        break;
    }
  }

  void handleNavigatingToPickup()
  {
    // Check if goal is pending acceptance
    if (nav_client_.isGoalPending()) {
      // Check for timeout
      if (nav_client_.checkGoalPendingTimeout(std::chrono::seconds(5))) {
        RCLCPP_ERROR(this->get_logger(), "Navigation goal acceptance timeout");
        state_machine_.transition(false, nav_client_.getLastError());
      }
      // Wait for callback to process acceptance/rejection
      return;
    }

    if (!nav_client_.isActive()) {
      // Check if goal was rejected
      if (nav_client_.getLastError() != "" && 
          nav_client_.getLastError().find("rejected") != std::string::npos) {
        RCLCPP_ERROR(this->get_logger(), "Navigation goal was rejected: %s",
          nav_client_.getLastError().c_str());
        state_machine_.transition(false, nav_client_.getLastError());
        return;
      }

      // Send new goal
      double pickup_x, pickup_y;
      state_machine_.getPickupLocation(pickup_x, pickup_y);
      
      RCLCPP_INFO(this->get_logger(), "Navigating to pickup location: (%.2f, %.2f)",
        pickup_x, pickup_y);
      
      if (!nav_client_.sendGoal(pickup_x, pickup_y, 0.0)) {
        RCLCPP_ERROR(this->get_logger(), "Failed to send navigation goal: %s",
          nav_client_.getLastError().c_str());
        state_machine_.transition(false, nav_client_.getLastError());
      }
    } else {
      // Goal is active, check if navigation completed
      bool success = nav_client_.waitForResult(std::chrono::seconds(1));
      if (success) {
        RCLCPP_INFO(this->get_logger(), "Reached pickup location");
        state_machine_.transition(true);
      } else if (nav_client_.getLastError() != "") {
        RCLCPP_WARN(this->get_logger(), "Navigation failed: %s",
          nav_client_.getLastError().c_str());
        state_machine_.transition(false, nav_client_.getLastError());
      }
    }
  }

  void handlePickingObject()
  {
    if (!manip_client_.isActive()) {
      RCLCPP_INFO(this->get_logger(), "Starting pick action");
      if (!manip_client_.pickObject()) {
        RCLCPP_ERROR(this->get_logger(), "Pick action failed: %s",
          manip_client_.getLastError().c_str());
        state_machine_.transition(false, manip_client_.getLastError());
      }
    } else {
      // Wait for manipulation to complete
      if (!manip_client_.isActive()) {
        // Pick completed
        bool success = true;  // In real implementation, check result
        if (success) {
          RCLCPP_INFO(this->get_logger(), "Pick action completed");
          state_machine_.transition(true);
        } else {
          state_machine_.transition(false, manip_client_.getLastError());
        }
      }
    }
  }

  void handleNavigatingToPlace()
  {
    // Check if goal is pending acceptance
    if (nav_client_.isGoalPending()) {
      // Check for timeout
      if (nav_client_.checkGoalPendingTimeout(std::chrono::seconds(5))) {
        RCLCPP_ERROR(this->get_logger(), "Navigation goal acceptance timeout");
        state_machine_.transition(false, nav_client_.getLastError());
      }
      // Wait for callback to process acceptance/rejection
      return;
    }

    if (!nav_client_.isActive()) {
      // Check if goal was rejected
      if (nav_client_.getLastError() != "" && 
          nav_client_.getLastError().find("rejected") != std::string::npos) {
        RCLCPP_ERROR(this->get_logger(), "Navigation goal was rejected: %s",
          nav_client_.getLastError().c_str());
        state_machine_.transition(false, nav_client_.getLastError());
        return;
      }

      // Send new goal
      double place_x, place_y;
      state_machine_.getPlaceLocation(place_x, place_y);
      
      RCLCPP_INFO(this->get_logger(), "Navigating to place location: (%.2f, %.2f)",
        place_x, place_y);
      
      if (!nav_client_.sendGoal(place_x, place_y, 0.0)) {
        RCLCPP_ERROR(this->get_logger(), "Failed to send navigation goal: %s",
          nav_client_.getLastError().c_str());
        state_machine_.transition(false, nav_client_.getLastError());
      }
    } else {
      // Goal is active, check if navigation completed
      bool success = nav_client_.waitForResult(std::chrono::seconds(1));
      if (success) {
        RCLCPP_INFO(this->get_logger(), "Reached place location");
        state_machine_.transition(true);
      } else if (nav_client_.getLastError() != "") {
        RCLCPP_WARN(this->get_logger(), "Navigation failed: %s",
          nav_client_.getLastError().c_str());
        state_machine_.transition(false, nav_client_.getLastError());
      }
    }
  }

  void handlePlacingObject()
  {
    if (!manip_client_.isActive()) {
      RCLCPP_INFO(this->get_logger(), "Starting place action");
      if (!manip_client_.placeObject()) {
        RCLCPP_ERROR(this->get_logger(), "Place action failed: %s",
          manip_client_.getLastError().c_str());
        state_machine_.transition(false, manip_client_.getLastError());
      }
    } else {
      // Wait for manipulation to complete
      if (!manip_client_.isActive()) {
        // Place completed
        bool success = true;  // In real implementation, check result
        if (success) {
          RCLCPP_INFO(this->get_logger(), "Place action completed");
          state_machine_.transition(true);
        } else {
          state_machine_.transition(false, manip_client_.getLastError());
        }
      }
    }
  }

  void handleReturningToIdle()
  {
    // Move arm to home position
    if (!manip_client_.isActive()) {
      manip_client_.moveToHome();
    } else {
      if (!manip_client_.isActive()) {
        RCLCPP_INFO(this->get_logger(), "Returned to idle");
        state_machine_.transition(true);
      }
    }
  }

  void handleError()
  {
    RCLCPP_ERROR(this->get_logger(), "Mission in ERROR state");
    // Attempt recovery
    if (state_machine_.getRetryCount() < 3) {
      RCLCPP_INFO(this->get_logger(), "Attempting recovery...");
      state_machine_.transition(true);  // Transition to recovering
    } else {
      RCLCPP_ERROR(this->get_logger(), "Max retries exceeded, aborting mission");
      state_machine_.reset();
    }
  }

  void handleRecovering()
  {
    RCLCPP_INFO(this->get_logger(), "Recovering from error...");
    // Simple recovery: reset to idle
    state_machine_.reset();
  }

  void handleSensorTimeout()
  {
    RCLCPP_WARN(this->get_logger(), "Handling sensor timeout");
    // Cancel current actions and wait
    nav_client_.cancelGoal();
    // Transition to recovering state
    if (state_machine_.getCurrentState() != MissionState::EMERGENCY_STOP) {
      state_machine_.transition(false, "Sensor timeout");
    }
  }

  void emergencyStopCallback(const std_msgs::msg::Bool::SharedPtr msg)
  {
    emergency_stop_active_ = msg->data;
    if (emergency_stop_active_) {
      RCLCPP_WARN(this->get_logger(), "Emergency stop signal received");
    } else {
      RCLCPP_INFO(this->get_logger(), "Emergency stop released");
    }
  }

  void sensorTimeoutCallback(const std_msgs::msg::Bool::SharedPtr msg)
  {
    if (msg->data) {
      sensor_timeout_count_++;
    }
  }

  void startMissionCallback(const geometry_msgs::msg::PoseStamped::SharedPtr msg)
  {
    // Get pickup location from message
    double pickup_x = msg->pose.position.x;
    double pickup_y = msg->pose.position.y;

    // Get place location from parameters (or use defaults).
    // Use get_parameter_or instead of declare_parameter to avoid
    // ParameterAlreadyDeclaredException when parameters are passed via launch.
    double place_x = this->get_parameter_or("place_location.x", 2.0);
    double place_y = this->get_parameter_or("place_location.y", 2.0);
    
    RCLCPP_INFO(this->get_logger(), "Starting mission: pickup (%.2f, %.2f) -> place (%.2f, %.2f)",
      pickup_x, pickup_y, place_x, place_y);
    
    state_machine_.startMission(pickup_x, pickup_y, place_x, place_y);
  }

  void publishStatus()
  {
    std_msgs::msg::String status_msg;
    status_msg.data = "State: " + state_machine_.getCurrentStateString();
    status_pub_->publish(status_msg);
  }
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<MissionControlNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}

