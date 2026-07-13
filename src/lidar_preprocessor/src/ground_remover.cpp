#include "lidar_preprocessor/ground_remover.hpp"

#include <memory>

#include "pcl/filters/extract_indices.h"
#include "pcl/segmentation/progressive_morphological_filter.h"

namespace lidar_preprocessor
{

PointCloud::Ptr remove_ground(const PointCloud::ConstPtr cloud, const GroundRemovalConfig & config)
{
  auto filtered = std::make_shared<PointCloud>();

  pcl::PointIndices::Ptr ground_indices(new pcl::PointIndices);
  pcl::ProgressiveMorphologicalFilter<pcl::PointXYZ> ground_filter;
  ground_filter.setInputCloud(cloud);
  ground_filter.setMaxWindowSize(config.max_window_size);
  ground_filter.setSlope(static_cast<float>(config.slope));
  ground_filter.setInitialDistance(static_cast<float>(config.initial_distance));
  ground_filter.setMaxDistance(static_cast<float>(config.max_distance));
  ground_filter.extract(ground_indices->indices);

  if (ground_indices->indices.empty()) {
    *filtered = *cloud;
    return filtered;
  }

  pcl::ExtractIndices<pcl::PointXYZ> extract;
  extract.setInputCloud(cloud);
  extract.setIndices(ground_indices);
  extract.setNegative(true);
  extract.filter(*filtered);
  return filtered;
}

}  // namespace lidar_preprocessor
