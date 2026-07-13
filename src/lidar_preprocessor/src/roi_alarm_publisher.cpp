#include "lidar_preprocessor/roi_alarm_publisher.hpp"

#include "lidar_preprocessor/msg/roi_alarm.hpp"

namespace lidar_preprocessor
{

size_t RoiConfig::valid_count(const rclcpp::Logger & logger) const
{
  const auto count = names.size();
  if (
    min_xs.size() == count && max_xs.size() == count &&
    min_ys.size() == count && max_ys.size() == count &&
    min_zs.size() == count && max_zs.size() == count &&
    point_thresholds.size() == count)
  {
    return count;
  }

  RCLCPP_ERROR(logger, "ROI parameter arrays must have the same length; ROI alarm is disabled.");
  return 0;
}

RoiAlarmPublisher::RoiAlarmPublisher(
  RoiConfig config,
  rclcpp::Publisher<msg::RoiAlarmArray>::SharedPtr alarm_pub,
  rclcpp::Publisher<visualization_msgs::msg::MarkerArray>::SharedPtr marker_pub,
  const rclcpp::Logger & logger)
: config_(std::move(config)),
  roi_count_(config_.valid_count(logger)),
  alarm_pub_(std::move(alarm_pub)),
  marker_pub_(std::move(marker_pub))
{
}

void RoiAlarmPublisher::publish(
  const PointCloud & cloud,
  const std_msgs::msg::Header & header) const
{
  msg::RoiAlarmArray alarms;
  alarms.header = header;

  std::vector<bool> alarm_states;
  alarm_states.reserve(roi_count_);
  for (size_t i = 0; i < roi_count_; ++i) {
    uint32_t count = 0;
    for (const auto & point : cloud.points) {
      if (
        point.x >= config_.min_xs[i] && point.x <= config_.max_xs[i] &&
        point.y >= config_.min_ys[i] && point.y <= config_.max_ys[i] &&
        point.z >= config_.min_zs[i] && point.z <= config_.max_zs[i])
      {
        ++count;
      }
    }

    msg::RoiAlarm alarm;
    alarm.name = config_.names[i];
    alarm.point_count = count;
    alarm.threshold = static_cast<uint32_t>(config_.point_thresholds[i]);
    alarm.alarm = count >= alarm.threshold;
    alarm_states.push_back(alarm.alarm);
    alarms.alarms.push_back(alarm);
  }

  alarm_pub_->publish(alarms);
  publish_markers(header, alarm_states);
}

void RoiAlarmPublisher::publish_markers(
  const std_msgs::msg::Header & header,
  const std::vector<bool> & alarm_states) const
{
  visualization_msgs::msg::MarkerArray markers;
  for (size_t i = 0; i < roi_count_; ++i) {
    visualization_msgs::msg::Marker marker;
    marker.header = header;
    marker.ns = "lidar_roi";
    marker.id = static_cast<int32_t>(i);
    marker.type = visualization_msgs::msg::Marker::CUBE;
    marker.action = visualization_msgs::msg::Marker::ADD;
    marker.pose.position.x = (config_.min_xs[i] + config_.max_xs[i]) / 2.0;
    marker.pose.position.y = (config_.min_ys[i] + config_.max_ys[i]) / 2.0;
    marker.pose.position.z = (config_.min_zs[i] + config_.max_zs[i]) / 2.0;
    marker.pose.orientation.w = 1.0;
    marker.scale.x = config_.max_xs[i] - config_.min_xs[i];
    marker.scale.y = config_.max_ys[i] - config_.min_ys[i];
    marker.scale.z = config_.max_zs[i] - config_.min_zs[i];
    marker.color.r = alarm_states[i] ? 1.0F : 0.0F;
    marker.color.g = alarm_states[i] ? 0.0F : 1.0F;
    marker.color.b = 0.0F;
    marker.color.a = 0.25F;
    markers.markers.push_back(marker);
  }
  marker_pub_->publish(markers);
}

}  // namespace lidar_preprocessor
