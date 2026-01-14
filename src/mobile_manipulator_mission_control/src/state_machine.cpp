#include "mobile_manipulator_mission_control/state_machine.hpp"
#include <stdexcept>

namespace mobile_manipulator_mission_control
{

StateMachine::StateMachine()
: current_state_(MissionState::IDLE),
  pickup_x_(0.0), pickup_y_(0.0),
  place_x_(0.0), place_y_(0.0),
  retry_count_(0),
  mission_active_(false)
{
}

std::string StateMachine::getCurrentStateString() const
{
  return stateToString(current_state_);
}

void StateMachine::transition(bool success, const std::string & error_message)
{
  switch (current_state_) {
    case MissionState::IDLE:
      // Should not transition from idle without starting mission
      break;

    case MissionState::NAVIGATING_TO_PICKUP:
      if (success) {
        current_state_ = MissionState::PICKING_OBJECT;
        resetRetry();
      } else {
        if (maxRetriesExceeded()) {
          current_state_ = MissionState::ERROR;
        } else {
          incrementRetry();
          // Stay in same state to retry
        }
      }
      break;

    case MissionState::PICKING_OBJECT:
      if (success) {
        current_state_ = MissionState::NAVIGATING_TO_PLACE;
        resetRetry();
      } else {
        if (maxRetriesExceeded()) {
          current_state_ = MissionState::ERROR;
        } else {
          incrementRetry();
          // Stay in same state to retry
        }
      }
      break;

    case MissionState::NAVIGATING_TO_PLACE:
      if (success) {
        current_state_ = MissionState::PLACING_OBJECT;
        resetRetry();
      } else {
        if (maxRetriesExceeded()) {
          current_state_ = MissionState::ERROR;
        } else {
          incrementRetry();
          // Stay in same state to retry
        }
      }
      break;

    case MissionState::PLACING_OBJECT:
      if (success) {
        current_state_ = MissionState::RETURNING_TO_IDLE;
        resetRetry();
      } else {
        if (maxRetriesExceeded()) {
          current_state_ = MissionState::ERROR;
        } else {
          incrementRetry();
          // Stay in same state to retry
        }
      }
      break;

    case MissionState::RETURNING_TO_IDLE:
      if (success) {
        current_state_ = MissionState::IDLE;
        mission_active_ = false;
        resetRetry();
      } else {
        // Even if return fails, go to idle
        current_state_ = MissionState::IDLE;
        mission_active_ = false;
      }
      break;

    case MissionState::ERROR:
      // Can transition to RECOVERING or IDLE
      if (success) {
        current_state_ = MissionState::RECOVERING;
      }
      break;

    case MissionState::RECOVERING:
      if (success) {
        // Try to resume from last state or go to idle
        current_state_ = MissionState::IDLE;
        mission_active_ = false;
      } else {
        current_state_ = MissionState::ERROR;
      }
      break;

    case MissionState::EMERGENCY_STOP:
      // Can only transition from emergency stop via reset
      break;
  }
}

void StateMachine::startMission(double pickup_x, double pickup_y, double place_x, double place_y)
{
  if (current_state_ != MissionState::IDLE && current_state_ != MissionState::ERROR) {
    throw std::runtime_error("Cannot start mission: not in IDLE or ERROR state");
  }

  pickup_x_ = pickup_x;
  pickup_y_ = pickup_y;
  place_x_ = place_x;
  place_y_ = place_y;
  current_state_ = MissionState::NAVIGATING_TO_PICKUP;
  mission_active_ = true;
  resetRetry();
}

void StateMachine::emergencyStop()
{
  current_state_ = MissionState::EMERGENCY_STOP;
  mission_active_ = false;
}

void StateMachine::reset()
{
  current_state_ = MissionState::IDLE;
  mission_active_ = false;
  resetRetry();
}

bool StateMachine::isMissionActive() const
{
  return mission_active_;
}

void StateMachine::getPickupLocation(double & x, double & y) const
{
  x = pickup_x_;
  y = pickup_y_;
}

void StateMachine::getPlaceLocation(double & x, double & y) const
{
  x = place_x_;
  y = place_y_;
}

void StateMachine::incrementRetry()
{
  retry_count_++;
}

void StateMachine::resetRetry()
{
  retry_count_ = 0;
}

bool StateMachine::maxRetriesExceeded() const
{
  return retry_count_ >= MAX_RETRIES;
}

std::string StateMachine::stateToString(MissionState state) const
{
  switch (state) {
    case MissionState::IDLE:
      return "IDLE";
    case MissionState::NAVIGATING_TO_PICKUP:
      return "NAVIGATING_TO_PICKUP";
    case MissionState::PICKING_OBJECT:
      return "PICKING_OBJECT";
    case MissionState::NAVIGATING_TO_PLACE:
      return "NAVIGATING_TO_PLACE";
    case MissionState::PLACING_OBJECT:
      return "PLACING_OBJECT";
    case MissionState::RETURNING_TO_IDLE:
      return "RETURNING_TO_IDLE";
    case MissionState::ERROR:
      return "ERROR";
    case MissionState::EMERGENCY_STOP:
      return "EMERGENCY_STOP";
    case MissionState::RECOVERING:
      return "RECOVERING";
    default:
      return "UNKNOWN";
  }
}

}  // namespace mobile_manipulator_mission_control



