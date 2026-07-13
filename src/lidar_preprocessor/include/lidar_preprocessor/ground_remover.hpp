#ifndef LIDAR_PREPROCESSOR__GROUND_REMOVER_HPP_
#define LIDAR_PREPROCESSOR__GROUND_REMOVER_HPP_

#include "lidar_preprocessor/voxel_downsampler.hpp"

namespace lidar_preprocessor
{

struct GroundRemovalConfig
{
  int max_window_size;
  double slope;
  double initial_distance;
  double max_distance;
};

PointCloud::Ptr remove_ground(const PointCloud::ConstPtr cloud, const GroundRemovalConfig & config);

}  // namespace lidar_preprocessor

#endif  // LIDAR_PREPROCESSOR__GROUND_REMOVER_HPP_
