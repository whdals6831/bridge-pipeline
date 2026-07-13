#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/point_cloud2.hpp>
#include <sensor_msgs/msg/point_field.hpp>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace
{
const sensor_msgs::msg::PointField * find_field(
  const sensor_msgs::msg::PointCloud2 & cloud, const std::string & name)
{
  const auto it = std::find_if(cloud.fields.begin(), cloud.fields.end(), [&](const auto & field) {
    return field.name == name;
  });
  return it == cloud.fields.end() ? nullptr : &*it;
}

float read_float32(const std::uint8_t * data)
{
  float value{};
  std::memcpy(&value, data, sizeof(value));
  return value;
}

std::uint8_t read_uint8_intensity(
  const std::uint8_t * data, const sensor_msgs::msg::PointField * field)
{
  if (field == nullptr) {
    return 0;
  }

  switch (field->datatype) {
    case sensor_msgs::msg::PointField::UINT8:
      return data[field->offset];
    case sensor_msgs::msg::PointField::FLOAT32: {
      const float value = read_float32(data + field->offset);
      if (value <= 0.0F) {
        return 0;
      }
      if (value >= 255.0F) {
        return 255;
      }
      return static_cast<std::uint8_t>(value);
    }
    default:
      return 0;
  }
}

std::vector<sensor_msgs::msg::PointField> xyzirc_fields()
{
  auto field = [](const char * name, const std::uint32_t offset, const std::uint8_t datatype) {
    sensor_msgs::msg::PointField point_field;
    point_field.name = name;
    point_field.offset = offset;
    point_field.datatype = datatype;
    point_field.count = 1;
    return point_field;
  };

  return {
    field("x", 0, sensor_msgs::msg::PointField::FLOAT32),
    field("y", 4, sensor_msgs::msg::PointField::FLOAT32),
    field("z", 8, sensor_msgs::msg::PointField::FLOAT32),
    field("intensity", 12, sensor_msgs::msg::PointField::UINT8),
    field("return_type", 13, sensor_msgs::msg::PointField::UINT8),
    field("channel", 14, sensor_msgs::msg::PointField::UINT16),
  };
}
}  // namespace

class PointCloudXyzircAdapterNode : public rclcpp::Node
{
public:
  PointCloudXyzircAdapterNode() : Node("pointcloud_xyzirc_adapter_node")
  {
    const auto input_topic = declare_parameter<std::string>("input_topic", "input");
    const auto output_topic = declare_parameter<std::string>("output_topic", "output");

    publisher_ = create_publisher<sensor_msgs::msg::PointCloud2>(output_topic, rclcpp::SensorDataQoS());
    subscription_ = create_subscription<sensor_msgs::msg::PointCloud2>(
      input_topic, rclcpp::SensorDataQoS(),
      [this](const sensor_msgs::msg::PointCloud2::SharedPtr msg) { convert_and_publish(*msg); });
  }

private:
  void convert_and_publish(const sensor_msgs::msg::PointCloud2 & input)
  {
    const auto * field_x = find_field(input, "x");
    const auto * field_y = find_field(input, "y");
    const auto * field_z = find_field(input, "z");
    if (!is_float32(field_x) || !is_float32(field_y) || !is_float32(field_z)) {
      RCLCPP_ERROR_THROTTLE(
        get_logger(), *get_clock(), 5000,
        "PointCloud2 must contain float32 x/y/z fields for XYZIRC adaptation");
      return;
    }

    const auto * field_intensity = find_field(input, "intensity");
    sensor_msgs::msg::PointCloud2 output;
    output.header = input.header;
    output.height = input.height;
    output.width = input.width;
    output.fields = xyzirc_fields();
    output.is_bigendian = false;
    output.point_step = 16;
    output.row_step = output.point_step * output.width;
    output.is_dense = input.is_dense;
    output.data.resize(static_cast<std::size_t>(output.row_step) * output.height);

    for (std::uint32_t row = 0; row < input.height; ++row) {
      for (std::uint32_t col = 0; col < input.width; ++col) {
        const auto * in = input.data.data() + row * input.row_step + col * input.point_step;
        auto * out = output.data.data() + row * output.row_step + col * output.point_step;
        copy_float32(out + 0, in + field_x->offset);
        copy_float32(out + 4, in + field_y->offset);
        copy_float32(out + 8, in + field_z->offset);
        out[12] = read_uint8_intensity(in, field_intensity);
        out[13] = 0;
        const std::uint16_t channel = 0;
        std::memcpy(out + 14, &channel, sizeof(channel));
      }
    }

    publisher_->publish(std::move(output));
  }

  static bool is_float32(const sensor_msgs::msg::PointField * field)
  {
    return field != nullptr && field->datatype == sensor_msgs::msg::PointField::FLOAT32;
  }

  static void copy_float32(std::uint8_t * output, const std::uint8_t * input)
  {
    std::memcpy(output, input, sizeof(float));
  }

  rclcpp::Publisher<sensor_msgs::msg::PointCloud2>::SharedPtr publisher_;
  rclcpp::Subscription<sensor_msgs::msg::PointCloud2>::SharedPtr subscription_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<PointCloudXyzircAdapterNode>());
  rclcpp::shutdown();
  return 0;
}
