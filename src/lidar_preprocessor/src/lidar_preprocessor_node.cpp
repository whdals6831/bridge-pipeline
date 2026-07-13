#include <memory>
#include <string>

#include "lidar_preprocessor/ground_remover.hpp"
#include "lidar_preprocessor/roi_alarm_publisher.hpp"
#include "lidar_preprocessor/voxel_downsampler.hpp"
#include "pcl_conversions/pcl_conversions.h"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/point_cloud2.hpp"

class LidarPreprocessorNode : public rclcpp::Node
{
public:
  LidarPreprocessorNode()
  : Node("lidar_preprocessor_node")
  {
    input_topic_ = declare_parameter<std::string>("input_topic", "/points_raw");
    const auto preprocessed_topic =
      declare_parameter<std::string>("preprocessed_topic", "/lidar/points_preprocessed");
    const auto roi_alarm_topic =
      declare_parameter<std::string>("roi_alarm_topic", "/lidar/roi_alarm");
    const auto roi_marker_topic =
      declare_parameter<std::string>("roi_marker_topic", "/lidar/roi_marker");
    enable_downsample_ = declare_parameter<bool>("enable_downsample", false);
    enable_ground_removal_ = declare_parameter<bool>("enable_ground_removal", false);
    enable_roi_alarm_ = declare_parameter<bool>("enable_roi_alarm", false);
    stamp_outputs_with_node_time_ = declare_parameter<bool>("stamp_outputs_with_node_time", true);
    voxel_leaf_size_ = declare_parameter<double>("voxel_leaf_size", 0.1);
    ground_config_ = {
      static_cast<int>(declare_parameter<int>("max_window_size", 10)),
      declare_parameter<double>("slope", 1.0),
      declare_parameter<double>("initial_distance", 0.5),
      declare_parameter<double>("max_distance", 50.0)};
    lidar_preprocessor::RoiConfig roi_config{
      declare_parameter<std::vector<std::string>>("roi_names", std::vector<std::string>{}),
      declare_parameter<std::vector<double>>("roi_min_xs", std::vector<double>{}),
      declare_parameter<std::vector<double>>("roi_max_xs", std::vector<double>{}),
      declare_parameter<std::vector<double>>("roi_min_ys", std::vector<double>{}),
      declare_parameter<std::vector<double>>("roi_max_ys", std::vector<double>{}),
      declare_parameter<std::vector<double>>("roi_min_zs", std::vector<double>{}),
      declare_parameter<std::vector<double>>("roi_max_zs", std::vector<double>{}),
      declare_parameter<std::vector<int64_t>>("roi_point_thresholds", std::vector<int64_t>{})};

    const auto qos = rclcpp::SensorDataQoS();
    preprocessed_pub_ =
      create_publisher<sensor_msgs::msg::PointCloud2>(preprocessed_topic, qos);
    roi_alarm_publisher_ = std::make_unique<lidar_preprocessor::RoiAlarmPublisher>(
      std::move(roi_config),
      create_publisher<lidar_preprocessor::msg::RoiAlarmArray>(roi_alarm_topic, qos),
      create_publisher<visualization_msgs::msg::MarkerArray>(roi_marker_topic, qos),
      get_logger());
    subscription_ = create_subscription<sensor_msgs::msg::PointCloud2>(
      input_topic_, qos,
      [this](sensor_msgs::msg::PointCloud2::ConstSharedPtr msg) {
        process(msg);
      });
  }

private:
  void process(const sensor_msgs::msg::PointCloud2::ConstSharedPtr msg)
  {
    auto input = std::make_shared<lidar_preprocessor::PointCloud>();
    pcl::fromROSMsg(*msg, *input);

    auto preprocessed =
      enable_downsample_ ? lidar_preprocessor::downsample_voxel(input, voxel_leaf_size_) : input;
    if (enable_ground_removal_) {
      preprocessed = lidar_preprocessor::remove_ground(preprocessed, ground_config_);
    }
    const auto header = output_header(msg->header);
    publish(*preprocessed, header, preprocessed_pub_);
    if (enable_roi_alarm_) {
      roi_alarm_publisher_->publish(*preprocessed, header);
    }
  }

  std_msgs::msg::Header output_header(const std_msgs::msg::Header & input_header) const
  {
    auto header = input_header;
    if (stamp_outputs_with_node_time_) {
      header.stamp = now();
    }
    return header;
  }

  void publish(
    const lidar_preprocessor::PointCloud & cloud,
    const std_msgs::msg::Header & header,
    const rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr & publisher) const
  {
    sensor_msgs::msg::PointCloud2 output;
    pcl::toROSMsg(cloud, output);
    output.header = header;
    publisher->publish(output);
  }

  std::string input_topic_;
  bool enable_downsample_;
  bool enable_ground_removal_;
  bool enable_roi_alarm_;
  bool stamp_outputs_with_node_time_;
  double voxel_leaf_size_;
  lidar_preprocessor::GroundRemovalConfig ground_config_;
  rclcpp::Subscription<sensor_msgs::msg::PointCloud2>::SharedPtr subscription_;
  rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr preprocessed_pub_;
  std::unique_ptr<lidar_preprocessor::RoiAlarmPublisher> roi_alarm_publisher_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<LidarPreprocessorNode>());
  rclcpp::shutdown();
  return 0;
}
