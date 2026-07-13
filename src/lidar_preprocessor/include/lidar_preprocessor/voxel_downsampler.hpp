#ifndef LIDAR_PREPROCESSOR__VOXEL_DOWNSAMPLER_HPP_
#define LIDAR_PREPROCESSOR__VOXEL_DOWNSAMPLER_HPP_

#include "pcl/point_cloud.h"
#include "pcl/point_types.h"

namespace lidar_preprocessor
{

using PointCloud = pcl::PointCloud<pcl::PointXYZ>;

PointCloud::Ptr downsample_voxel(const PointCloud::ConstPtr cloud, double leaf_size);

}  // namespace lidar_preprocessor

#endif  // LIDAR_PREPROCESSOR__VOXEL_DOWNSAMPLER_HPP_
