#ifndef LIDAR_PREPROCESSOR__ROI_ALARM_PUBLISHER_HPP_
#define LIDAR_PREPROCESSOR__ROI_ALARM_PUBLISHER_HPP_

#include <string>
#include <vector>

#include "lidar_preprocessor/msg/roi_alarm_array.hpp"
#include "lidar_preprocessor/voxel_downsampler.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/header.hpp"
#include "visualization_msgs/msg/marker_array.hpp"

namespace lidar_preprocessor
{

struct RoiConfig
{
  std::vector<std::string> names;
  std::vector<double> min_xs;
  std::vector<double> max_xs;
  std::vector<double> min_ys;
  std::vector<double> max_ys;
  std::vector<double> min_zs;
  std::vector<double> max_zs;
  std::vector<int64_t> point_thresholds;

  size_t valid_count(const rclcpp::Logger & logger) const;
};

class RoiAlarmPublisher
{
public:
  RoiAlarmPublisher(
    RoiConfig config,
    rclcpp::Publisher<msg::RoiAlarmArray>::SharedPtr alarm_pub,
    rclcpp::Publisher<visualization_msgs::msg::MarkerArray>::SharedPtr marker_pub,
    const rclcpp::Logger & logger);

  void publish(const PointCloud & cloud, const std_msgs::msg::Header & header) const;

private:
  void publish_markers(
    const std_msgs::msg::Header & header,
    const std::vector<bool> & alarm_states) const;

  RoiConfig config_;
  size_t roi_count_;
  rclcpp::Publisher<msg::RoiAlarmArray>::SharedPtr alarm_pub_;
  rclcpp::Publisher<visualization_msgs::msg::MarkerArray>::SharedPtr marker_pub_;
};

}  // namespace lidar_preprocessor

#endif  // LIDAR_PREPROCESSOR__ROI_ALARM_PUBLISHER_HPP_
