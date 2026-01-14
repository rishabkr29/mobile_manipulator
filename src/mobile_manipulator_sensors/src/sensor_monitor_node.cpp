#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "sensor_msgs/msg/imu.hpp"
#include "std_msgs/msg/bool.hpp"
#include <chrono>
#include <memory>

using namespace std::chrono_literals;

/**
 * @brief Sensor Monitor Node
 * 
 * Monitors LiDAR and IMU/Camera sensors for timeouts and publishes
 * timeout signals to mission control
 */
class SensorMonitorNode : public rclcpp::Node
{
public:
  SensorMonitorNode()
  : Node("sensor_monitor_node"),
    last_lidar_time_(this->now()),
    last_imu_time_(this->now()),
    lidar_timeout_(false),
    imu_timeout_(false)
  {
    // Parameters
    lidar_timeout_threshold_ = this->declare_parameter("lidar_timeout_seconds", 2.0);
    imu_timeout_threshold_ = this->declare_parameter("imu_timeout_seconds", 2.0);

    // Subscribers
    lidar_sub_ = this->create_subscription<sensor_msgs::msg::LaserScan>(
      "scan", 10,
      std::bind(&SensorMonitorNode::lidarCallback, this, std::placeholders::_1));

    imu_sub_ = this->create_subscription<sensor_msgs::msg::Imu>(
      "imu", 10,
      std::bind(&SensorMonitorNode::imuCallback, this, std::placeholders::_1));

    // Publishers
    sensor_timeout_pub_ = this->create_publisher<std_msgs::msg::Bool>(
      "sensor_timeout", 10);

    // Monitor timer
    monitor_timer_ = this->create_wall_timer(
      500ms, std::bind(&SensorMonitorNode::monitorSensors, this));

    RCLCPP_INFO(this->get_logger(), "Sensor Monitor Node started");
    RCLCPP_INFO(this->get_logger(), "LiDAR timeout threshold: %.1f s", lidar_timeout_threshold_);
    RCLCPP_INFO(this->get_logger(), "IMU timeout threshold: %.1f s", imu_timeout_threshold_);
  }

private:
  void lidarCallback(const sensor_msgs::msg::LaserScan::SharedPtr msg)
  {
    last_lidar_time_ = this->now();
    lidar_timeout_ = false;
  }

  void imuCallback(const sensor_msgs::msg::Imu::SharedPtr msg)
  {
    last_imu_time_ = this->now();
    imu_timeout_ = false;
  }

  void monitorSensors()
  {
    auto now = this->now();
    bool timeout_detected = false;

    // Check LiDAR timeout
    auto lidar_elapsed = (now - last_lidar_time_).seconds();
    if (lidar_elapsed > lidar_timeout_threshold_) {
      if (!lidar_timeout_) {
        RCLCPP_WARN(this->get_logger(), "LiDAR timeout detected (%.2f s since last message)",
          lidar_elapsed);
        lidar_timeout_ = true;
        timeout_detected = true;
      }
    }

    // Check IMU timeout
    auto imu_elapsed = (now - last_imu_time_).seconds();
    if (imu_elapsed > imu_timeout_threshold_) {
      if (!imu_timeout_) {
        RCLCPP_WARN(this->get_logger(), "IMU timeout detected (%.2f s since last message)",
          imu_elapsed);
        imu_timeout_ = true;
        timeout_detected = true;
      }
    }

    // Publish timeout signal
    std_msgs::msg::Bool timeout_msg;
    timeout_msg.data = timeout_detected;
    sensor_timeout_pub_->publish(timeout_msg);

    // Log sensor status periodically
    static int log_counter = 0;
    if (++log_counter % 20 == 0) {  // Every 10 seconds
      RCLCPP_DEBUG(this->get_logger(),
        "Sensor status - LiDAR: %.2f s ago, IMU: %.2f s ago",
        lidar_elapsed, imu_elapsed);
    }
  }

  rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr lidar_sub_;
  rclcpp::Subscription<sensor_msgs::msg::Imu>::SharedPtr imu_sub_;
  rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr sensor_timeout_pub_;
  rclcpp::TimerBase::SharedPtr monitor_timer_;

  rclcpp::Time last_lidar_time_;
  rclcpp::Time last_imu_time_;
  double lidar_timeout_threshold_;
  double imu_timeout_threshold_;
  bool lidar_timeout_;
  bool imu_timeout_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<SensorMonitorNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}



