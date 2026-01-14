#ifndef MOBILE_MANIPULATOR_MISSION_CONTROL__STATE_MACHINE_HPP_
#define MOBILE_MANIPULATOR_MISSION_CONTROL__STATE_MACHINE_HPP_

#include <string>
#include <memory>
#include <chrono>

namespace mobile_manipulator_mission_control
{

/**
 * @brief Enumeration of mission states
 */
enum class MissionState
{
  IDLE,                    // Initial state, waiting for mission
  NAVIGATING_TO_PICKUP,    // Moving to pickup location
  PICKING_OBJECT,          // Performing pick action
  NAVIGATING_TO_PLACE,     // Moving to place location
  PLACING_OBJECT,          // Performing place action
  RETURNING_TO_IDLE,       // Returning to home position
  ERROR,                   // Error state requiring recovery
  EMERGENCY_STOP,          // Emergency stop activated
  RECOVERING               // Recovering from error
};

/**
 * @brief State Machine class for mission control
 * 
 * Manages the state transitions and coordinates navigation and manipulation
 */
class StateMachine
{
public:
  StateMachine();
  ~StateMachine() = default;

  /**
   * @brief Get current state
   */
  MissionState getCurrentState() const { return current_state_; }

  /**
   * @brief Get current state as string
   */
  std::string getCurrentStateString() const;

  /**
   * @brief Transition to next state based on current state and event
   * @param success Whether the current action succeeded
   * @param error_message Error message if action failed
   */
  void transition(bool success, const std::string & error_message = "");

  /**
   * @brief Start a new mission
   * @param pickup_x Pickup location x coordinate
   * @param pickup_y Pickup location y coordinate
   * @param place_x Place location x coordinate
   * @param place_y Place location y coordinate
   */
  void startMission(double pickup_x, double pickup_y, double place_x, double place_y);

  /**
   * @brief Trigger emergency stop
   */
  void emergencyStop();

  /**
   * @brief Reset state machine to idle
   */
  void reset();

  /**
   * @brief Check if mission is active
   */
  bool isMissionActive() const;

  /**
   * @brief Get mission parameters
   */
  void getPickupLocation(double & x, double & y) const;
  void getPlaceLocation(double & x, double & y) const;

  /**
   * @brief Get retry count for current action
   */
  int getRetryCount() const { return retry_count_; }

  /**
   * @brief Increment retry count
   */
  void incrementRetry();

  /**
   * @brief Reset retry count
   */
  void resetRetry();

  /**
   * @brief Check if max retries exceeded
   */
  bool maxRetriesExceeded() const;

private:
  MissionState current_state_;
  double pickup_x_, pickup_y_;
  double place_x_, place_y_;
  int retry_count_;
  static constexpr int MAX_RETRIES = 3;
  bool mission_active_;

  /**
   * @brief Convert state enum to string
   */
  std::string stateToString(MissionState state) const;
};

}  // namespace mobile_manipulator_mission_control

#endif  // MOBILE_MANIPULATOR_MISSION_CONTROL__STATE_MACHINE_HPP_



