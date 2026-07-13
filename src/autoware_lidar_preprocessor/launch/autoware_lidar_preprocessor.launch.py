from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.conditions import IfCondition, UnlessCondition
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def package_file(*parts):
    return PathJoinSubstitution([FindPackageShare('autoware_lidar_preprocessor'), *parts])


def generate_launch_description():
    adapted_topic = LaunchConfiguration('adapted_topic')
    crop_output_topic = LaunchConfiguration('crop_output_topic')
    ground_output_topic = LaunchConfiguration('ground_output_topic')

    adapter_node = Node(
        package='autoware_lidar_preprocessor',
        executable='pointcloud_xyzirc_adapter_node',
        name='pointcloud_xyzirc_adapter',
        output='screen',
        parameters=[
            {
                'input_topic': crop_output_topic,
                'output_topic': adapted_topic,
            }
        ],
    )

    crop_box_node = Node(
        package='autoware_crop_box_filter',
        executable='crop_box_filter',
        name='autoware_crop_box_filter',
        output='screen',
        remappings=[
            ('input', LaunchConfiguration('input_topic')),
            ('output', crop_output_topic),
        ],
        parameters=[
            LaunchConfiguration('crop_box_param_file'),
            {
                'input_frame': LaunchConfiguration('input_frame'),
                'output_frame': LaunchConfiguration('output_frame'),
                'input_pointcloud_frame': LaunchConfiguration('input_pointcloud_frame'),
            },
        ],
    )

    cpu_ground_filter_node = Node(
        package='autoware_ground_segmentation',
        executable='scan_ground_filter_node',
        name='autoware_scan_ground_filter',
        output='screen',
        condition=UnlessCondition(LaunchConfiguration('use_gpu_ground_filter')),
        remappings=[
            ('input', adapted_topic),
            ('output', ground_output_topic),
        ],
        parameters=[
            LaunchConfiguration('ground_segmentation_param_file'),
            LaunchConfiguration('vehicle_info_param_file'),
        ],
    )

    gpu_ground_filter_node = Node(
        package='autoware_ground_segmentation_cuda',
        executable='cuda_scan_ground_segmentation_filter_node',
        name='autoware_cuda_scan_ground_filter',
        output='screen',
        condition=IfCondition(LaunchConfiguration('use_gpu_ground_filter')),
        remappings=[
            ('~/input/pointcloud', adapted_topic),
            ('~/output/pointcloud', ground_output_topic),
        ],
        parameters=[LaunchConfiguration('cuda_ground_segmentation_param_file')],
    )

    clustering_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            PathJoinSubstitution(
                [
                    FindPackageShare('autoware_euclidean_cluster'),
                    'launch',
                    'euclidean_cluster.launch.py',
                ]
            )
        ),
        launch_arguments={
            'input_pointcloud': ground_output_topic,
            'output_clusters': LaunchConfiguration('output_clusters_topic'),
            'euclidean_param_path': LaunchConfiguration('euclidean_param_file'),
            'voxel_grid_based_euclidean_param_path': LaunchConfiguration(
                'voxel_grid_based_euclidean_param_file'
            ),
            'use_low_height_cropbox': LaunchConfiguration('use_low_height_cropbox'),
            'use_pointcloud_container': LaunchConfiguration('use_pointcloud_container'),
            'pointcloud_container_name': LaunchConfiguration('pointcloud_container_name'),
        }.items(),
    )

    return LaunchDescription(
        [
            DeclareLaunchArgument('input_topic', default_value='/points_raw'),
            DeclareLaunchArgument('adapted_topic', default_value='/lidar/autoware/points_xyzirc'),
            DeclareLaunchArgument('crop_output_topic', default_value='/lidar/autoware/cropped'),
            DeclareLaunchArgument('ground_output_topic', default_value='/lidar/autoware/no_ground'),
            DeclareLaunchArgument('output_clusters_topic', default_value='/lidar/autoware/clusters'),
            DeclareLaunchArgument('input_frame', default_value='base_link'),
            DeclareLaunchArgument('output_frame', default_value='base_link'),
            DeclareLaunchArgument('input_pointcloud_frame', default_value='base_link'),
            DeclareLaunchArgument('use_gpu_ground_filter', default_value='false'),
            DeclareLaunchArgument('use_low_height_cropbox', default_value='false'),
            DeclareLaunchArgument('use_pointcloud_container', default_value='false'),
            DeclareLaunchArgument('pointcloud_container_name', default_value='pointcloud_container'),
            DeclareLaunchArgument(
                'crop_box_param_file',
                default_value=package_file('config', 'crop_box_filter.param.yaml'),
            ),
            DeclareLaunchArgument(
                'ground_segmentation_param_file',
                default_value=package_file('config', 'scan_ground_filter.param.yaml'),
            ),
            DeclareLaunchArgument(
                'cuda_ground_segmentation_param_file',
                default_value=package_file('config', 'cuda_scan_ground_filter.param.yaml'),
            ),
            DeclareLaunchArgument(
                'euclidean_param_file',
                default_value=package_file('config', 'euclidean_cluster.param.yaml'),
            ),
            DeclareLaunchArgument(
                'voxel_grid_based_euclidean_param_file',
                default_value=package_file('config', 'voxel_grid_based_euclidean_cluster.param.yaml'),
            ),
            DeclareLaunchArgument(
                'vehicle_info_param_file',
                default_value=PathJoinSubstitution(
                    [
                        FindPackageShare('autoware_vehicle_info_utils'),
                        'config',
                        'vehicle_info.param.yaml',
                    ]
                ),
            ),
            crop_box_node,
            adapter_node,
            cpu_ground_filter_node,
            gpu_ground_filter_node,
            clustering_launch,
        ]
    )
