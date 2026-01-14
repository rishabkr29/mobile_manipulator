# Mobile Manipulator Mission Control System

A comprehensive ROS2 Humble solution for coordinating mobile manipulation tasks, integrating navigation (Nav2) and manipulation capabilities with robust error handling and sensor monitoring.

## System Architecture

### Overview

The system consists of three main packages:

1. **mobile_manipulator_description**: URDF models and launch files for the mobile manipulator (TurtleBot3 + Doosan arm)
2. **mobile_manipulator_mission_control**: State machine-based mission control system
3. **mobile_manipulator_sensors**: Sensor monitoring and timeout detection

### Architecture Diagram

```
┌─────────────────────────────────────────────────────────────┐
│                    Mission Control Node                     │
│  ┌──────────────────────────────────────────────────────┐   │
│  │              State Machine                            │  │
│  │  IDLE → NAV_TO_PICKUP → PICK → NAV_TO_PLACE → PLACE│  │
│  └──────────────────────────────────────────────────────┘   │
│           │                    │                            │
│           ▼                             ▼                            │
│  ┌──────────────┐    ┌──────────────────┐                   │
│  │ Navigation   │    │  Manipulation    │                   │
│  │   Client     │    │     Client       │                   │
│  └──────────────┘    └──────────────────┘                   │
│           │                    │                            │
└───────────┼────────────────────┼────────────────────────────┘
            │                    │
                  ▼                             ▼
    ┌──────────────┐    ┌──────────────────┐
    │    Nav2      │    │  Arm Controller  │
    │  (Navigate)  │    │  (Joint Traj)    │
    └──────────────┘    └──────────────────┘

┌─────────────────────────────────────────────────────────────┐
│              Sensor Monitor Node                            │
│  ┌──────────────┐         ┌──────────────┐                  │
│  │   LiDAR      │         │     IMU      │                  │
│  │  Monitor     │         │   Monitor    │                  │
│  └──────────────┘         └──────────────┘                  │
│           │                    │                            │
│           └──────────┬─────────┘                            │
│                      ▼                                      │
│              Timeout Detection                              │
└─────────────────────────────────────────────────────────────┘
```

### State Machine

The mission control system implements a finite state machine with the following states:

1. **IDLE**: Initial state, waiting for mission start
2. **NAVIGATING_TO_PICKUP**: Moving to pickup location using Nav2
3. **PICKING_OBJECT**: Performing pick action with manipulator
4. **NAVIGATING_TO_PLACE**: Moving to place location
5. **PLACING_OBJECT**: Performing place action
6. **RETURNING_TO_IDLE**: Returning arm to home position
7. **ERROR**: Error state requiring recovery
8. **EMERGENCY_STOP**: Emergency stop activated
9. **RECOVERING**: Recovering from error

### Edge Case Handling

The system handles the following real-world edge cases:

1. **Navigation Blockages**: Automatic retry (up to 3 attempts) with state persistence
2. **Manipulation Failures**: Retry mechanism with error reporting
3. **Sensor Timeouts**: Graceful recovery with timeout detection for LiDAR and IMU
4. **Emergency Stop**: Immediate halt of all operations with safe state transition

## Package Structure

```
mobile_manipulator/
├── src/
│   ├── mobile_manipulator_description/
│   │   ├── urdf/
│   │   │   ├── doosan_arm.urdf.xacro      # 6-DOF arm URDF
│   │   │   └── mobile_manipulator.urdf.xacro  # Combined robot
│   │   ├── config/
│   │   │   └── arm_controllers.yaml       # Arm controller config
│   │   └── launch/
│   │       ├── mobile_manipulator_gazebo.launch.py
│   │       └── complete_system.launch.py
│   │
│   ├── mobile_manipulator_mission_control/
│   │   ├── include/
│   │   │   └── mobile_manipulator_mission_control/
│   │   │       ├── state_machine.hpp
│   │   │       ├── navigation_client.hpp
│   │   │       └── manipulation_client.hpp
│   │   ├── src/
│   │   │   ├── state_machine.cpp
│   │   │   ├── navigation_client.cpp
│   │   │   ├── manipulation_client.cpp
│   │   │   └── mission_control_node.cpp
│   │   └── launch/
│   │       └── mission_control.launch.py
│   │
│   └── mobile_manipulator_sensors/
│       ├── src/
│       │   └── sensor_monitor_node.cpp
│       └── launch/
│           └── sensor_monitor.launch.py
│
└── README.md
```

## Dependencies

### ROS2 Packages
- `rclcpp`, `rclcpp_action`
- `nav2_msgs`, `nav2_bringup` (for Nav2)
- `geometry_msgs`, `std_msgs`, `sensor_msgs`
- `tf2_ros`, `tf2_geometry_msgs`
- `trajectory_msgs`
- `turtlebot3_description`
- `gazebo_ros`, `robot_state_publisher`
- `joint_state_publisher`

### System Dependencies
- ROS2 Humble
- Gazebo Classic or Ignition
- Nav2 stack
- MoveIt2 (optional, for advanced manipulation)

## Building the Workspace

1. **Clone and navigate to workspace:**
   ```bash
   cd /home/ros_master/Desktop/my_projects/mobile_manipulator
   ```

2. **Install dependencies:**
   ```bash
   rosdep update
   rosdep install --from-paths src --ignore-src -r -y
   ```

3. **Build the workspace:**
   ```bash
   colcon build --symlink-install
   ```

4. **Source the workspace:**
   ```bash
   source install/setup.bash
   ```

## Running the System

### Option 1: Complete System (Recommended)

Launch the complete system with robot, industrial-style world, mission control, and sensors.

You will typically use **three or four terminals**:

- **Terminal 1 – Gazebo + robot + mission control + sensors**

```bash
export TURTLEBOT3_MODEL=burger
cd /home/ros_master/Desktop/my_projects/mobile_manipulator
source install/setup.bash

ros2 launch mobile_manipulator_description complete_system.launch.py
```

- **Terminal 2 – Static transform (odom → base_link)**

Nav2 expects an `odom` frame. For this assignment, a simple static TF is sufficient:

```bash
source /opt/ros/humble/setup.bash
cd /home/ros_master/Desktop/my_projects/mobile_manipulator
source install/setup.bash

ros2 run tf2_ros static_transform_publisher 0 0 0 0 0 0 odom base_link
```

- **Terminal 3 – Nav2 bringup (navigation stack)**

```bash
source /opt/ros/humble/setup.bash
cd /home/ros_master/Desktop/my_projects/mobile_manipulator
source install/setup.bash

ros2 launch nav2_bringup bringup_launch.py \
  use_sim_time:=true \
  map:=/opt/ros/humble/share/nav2_bringup/maps/turtlebot3_world.yaml
```

- **Terminal 4 – (Optional) RViz2 for visualization**

```bash
source /opt/ros/humble/setup.bash
cd /home/ros_master/Desktop/my_projects/mobile_manipulator
source install/setup.bash

rviz2
```

In RViz2, set **Fixed Frame** to `map` and add `Map`, `TF`, `LaserScan` (`/scan`), and `RobotModel` displays.

### Option 2: Individual Components

You can also launch each part separately if you prefer:

**1. Launch world + robot in Gazebo:**
```bash
export TURTLEBOT3_MODEL=burger
cd /home/ros_master/Desktop/my_projects/mobile_manipulator
source install/setup.bash

ros2 launch mobile_manipulator_description mobile_manipulator_gazebo.launch.py
```

**2. Launch Nav2 (in separate terminal):**
```bash
source /opt/ros/humble/setup.bash
cd /home/ros_master/Desktop/my_projects/mobile_manipulator
source install/setup.bash

ros2 launch nav2_bringup bringup_launch.py \
  use_sim_time:=true \
  map:=/opt/ros/humble/share/nav2_bringup/maps/turtlebot3_world.yaml
```

**3. Launch mission control:**
```bash
source /opt/ros/humble/setup.bash
cd /home/ros_master/Desktop/my_projects/mobile_manipulator
source install/setup.bash

ros2 launch mobile_manipulator_mission_control mission_control.launch.py
```

**4. Launch sensor monitor:**
```bash
source /opt/ros/humble/setup.bash
cd /home/ros_master/Desktop/my_projects/mobile_manipulator
source install/setup.bash

ros2 launch mobile_manipulator_sensors sensor_monitor.launch.py
```

### Starting a Mission

To start a mission, publish a goal to the `start_mission` topic:

```bash
ros2 topic pub --once /start_mission geometry_msgs/msg/PoseStamped "
header:
  frame_id: 'map'
pose:
  position:
    x: 1.0
    y: 1.0
    z: 0.0
  orientation:
    w: 1.0
"
```

The place location is configured via parameters (default: x=2.0, y=2.0).

### What Happens During a Mission

- **IDLE**: `mission_control_node` waits for a `/start_mission` pose (pickup location in `map` frame).
- **NAVIGATING_TO_PICKUP**: `NavigationClient` sends a Nav2 `navigate_to_pose` goal to the pickup pose.
- **PICKING_OBJECT**: `ManipulationClient` sends joint trajectories to move the arm to pre-pick, pick, and lift positions, and closes the gripper.
- **NAVIGATING_TO_PLACE**: another Nav2 goal is sent to the configured place pose.
- **PLACING_OBJECT**: the arm moves to pre-place/place positions, opens the gripper, and retracts.
- **RETURNING_TO_IDLE**: the arm is commanded to a home posture and the FSM returns to `IDLE`.
- **ERROR / RECOVERING / EMERGENCY_STOP**: edge cases (navigation failure, manipulation failure, sensor timeout, emergency stop) drive the FSM into safe states with retries or reset.

### Monitoring Mission Status

Check mission status:
```bash
ros2 topic echo /mission_status
```

Monitor state transitions:
```bash
ros2 topic echo /mission_status --field data
```

## System Features

### 1. State Machine Implementation
- Robust state transitions with error handling
- Retry logic for failed operations
- Emergency stop capability
- Recovery mechanisms

### 2. Navigation Integration
- Nav2 action client integration
- Goal monitoring and feedback
- Automatic retry on failure
- Timeout handling

### 3. Manipulation Control
- Joint trajectory control
- Gripper control
- Pick and place sequences
- Home position return

### 4. Sensor Monitoring
- LiDAR timeout detection
- IMU timeout detection
- Graceful degradation on sensor loss
- Timeout notification to mission control

### 5. Edge Case Handling

#### Navigation Blockages
- Automatic retry (up to 3 attempts)
- State persistence during retries
- Error reporting and logging

#### Manipulation Failures
- Retry mechanism with configurable attempts
- Error state transition
- Recovery procedures

#### Sensor Timeouts
- Configurable timeout thresholds
- Timeout detection and notification
- Graceful system response

#### Emergency Stop
- Immediate action cancellation
- Safe state transition
- System-wide halt capability

## Configuration

### Mission Control Parameters

Edit launch files or use parameter files:

```yaml
mission_control_node:
  ros__parameters:
    place_location:
      x: 2.0
      y: 2.0
```

### Sensor Monitor Parameters

```yaml
sensor_monitor_node:
  ros__parameters:
    lidar_timeout_seconds: 2.0
    imu_timeout_seconds: 2.0
```

### Arm Controller Configuration

Edit `mobile_manipulator_description/config/arm_controllers.yaml` to configure:
- Joint limits
- Controller gains
- Update rates

## Testing

### Unit Testing
```bash
colcon test --packages-select mobile_manipulator_mission_control
colcon test-result --verbose
```

### Integration Testing

1. **Test navigation:**
   ```bash
   ros2 action send_goal /navigate_to_pose nav2_msgs/action/NavigateToPose "{pose: {header: {frame_id: 'map'}, pose: {position: {x: 1.0, y: 1.0}}}}"
   ```

2. **Test emergency stop:**
   ```bash
   ros2 topic pub --once /emergency_stop std_msgs/msg/Bool "data: true"
   ```

3. **Test sensor timeout:**
   ```bash
   # Stop LiDAR publishing to trigger timeout
   ros2 topic pub --once /sensor_timeout std_msgs/msg/Bool "data: true"
   ```

## Troubleshooting

### Common Issues

1. **Navigation action server not found:**
   - Ensure Nav2 is running: `ros2 launch nav2_bringup bringup_launch.py`
   - Check action server: `ros2 action list`

2. **Arm controller not responding:**
   - Verify controller is loaded: `ros2 control list_controllers`
   - Check joint state publisher is running

3. **Sensor timeouts:**
   - Verify sensor topics are publishing: `ros2 topic list`
   - Check timeout thresholds in parameters

4. **URDF parsing errors:**
   - Ensure TurtleBot3 description is installed
   - Check xacro syntax in URDF files

5. **Nav2 keeps saying "Navigation action server not available":**
   - Ensure Nav2 is running (see Nav2 bringup command above).
   - Check that `/navigate_to_pose` exists: `ros2 action list | grep navigate_to_pose`.

6. **Nav2 logs "Timed out waiting for transform from base_link to odom":**
   - Run the static TF publisher:  
     `ros2 run tf2_ros static_transform_publisher 0 0 0 0 0 0 odom base_link`

7. **Gazebo warnings about missing TurtleBot3 meshes or `turtlebot3_autorace_2020` model:**
   - Install TurtleBot3 Gazebo models: `sudo apt install ros-humble-turtlebot3-gazebo`.
   - These warnings mainly affect visuals; the mission logic and state machine still function.

## Future Enhancements

### Bonus Features (Optional)
- [ ] Camera-based object verification
- [ ] Concurrent task execution (queue multiple goals)
- [ ] Energy-aware behaviors (battery monitoring)
- [ ] Safety-aware behaviors (obstacle zones)
- [ ] MoveIt2 integration for advanced planning
- [ ] Perception pipeline for object detection

## Code Quality

- **Modularity**: Clear separation of concerns across packages
- **Documentation**: Comprehensive comments and README
- **Error Handling**: Robust error handling and recovery
- **ROS2 Best Practices**: Proper use of actions, services, and topics
- **State Management**: Well-defined state machine with clear transitions

## Acknowledgments

- TurtleBot3 team for the mobile base
- Nav2 team for navigation stack
- ROS2 community for excellent tooling



