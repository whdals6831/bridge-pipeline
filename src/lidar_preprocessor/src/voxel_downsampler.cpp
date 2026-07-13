#include "lidar_preprocessor/voxel_downsampler.hpp"

#include <memory>

#include "pcl/filters/voxel_grid.h"

namespace lidar_preprocessor
{

PointCloud::Ptr downsample_voxel(const PointCloud::ConstPtr cloud, const double leaf_size)
{
  auto filtered = std::make_shared<PointCloud>();
  if (leaf_size <= 0.0) {
    *filtered = *cloud;
    return filtered;
  }

  pcl::VoxelGrid<pcl::PointXYZ> voxel_grid;
  voxel_grid.setInputCloud(cloud);
  voxel_grid.setLeafSize(leaf_size, leaf_size, leaf_size);
  voxel_grid.filter(*filtered);
  return filtered;
}

}  // namespace lidar_preprocessor
