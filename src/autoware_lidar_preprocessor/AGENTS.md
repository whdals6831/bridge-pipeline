# AGENTS.md

## Module Context

`autoware_lidar_preprocessor`는 Autoware의 기존 crop box, 지면 제거, Euclidean clustering 노드를 조합하는 launch/config와 PointCloud2 XYZIRC adapter 노드를 포함하는 `ament_cmake` 패키지다. Autoware 소스는 복사하지 않고, Autoware 워크스페이스가 먼저 빌드 및 source 되어 있다는 전제로 동작한다.

## Tech Stack & Constraints

- 런타임 의존성: `autoware_crop_box_filter`, `autoware_ground_segmentation`, `autoware_ground_segmentation_cuda`, `autoware_euclidean_cluster`, `autoware_vehicle_info_utils`, `rclcpp`, `sensor_msgs`, `launch`, `launch_ros`.
- 이 패키지는 Autoware 알고리즘을 재구현하지 않는다. 자체 C++ 코드는 입력 PointCloud2를 Autoware 지면 제거 노드가 요구하는 XYZIRC 레이아웃으로 변환하는 adapter에만 둔다.
- 기본 파이프라인은 `crop_box_filter -> pointcloud_xyzirc_adapter_node -> scan_ground_filter_node -> euclidean_cluster` 순서다.
- `use_gpu_ground_filter:=true`이면 지면 제거 단계만 `cuda_scan_ground_segmentation_filter_node`로 바꾼다.
- crop box, ground segmentation, clustering 튜닝 값은 `config/*.param.yaml`에 둔다.
- 입력 토픽, 중간 토픽, 출력 클러스터 토픽, frame ID, GPU 사용 여부는 launch 인자로 유지한다.

## Operational Commands

- 패키지 빌드: `colcon build --symlink-install --packages-select autoware_lidar_preprocessor`
- CPU MVP 실행: `ros2 launch autoware_lidar_preprocessor autoware_lidar_preprocessor.launch.py input_topic:=<point_cloud_topic>`
- GPU 지면 제거 실행: `ros2 launch autoware_lidar_preprocessor autoware_lidar_preprocessor.launch.py input_topic:=<point_cloud_topic> use_gpu_ground_filter:=true`

## Local Golden Rules

- Autoware 노드 구현을 이 패키지로 복사하지 않는다. 단, PointCloud2 레이아웃 adapter는 이 패키지 소유로 유지한다.
- GPU 스위치는 실제 GPU 대체 노드가 있는 단계에만 추가한다.
- 장비별 frame ID, 센서 토픽, ROI 범위는 코드에 고정하지 말고 launch 인자나 YAML로 조정한다.
- Autoware launch/config 인터페이스가 바뀌면 이 패키지의 launch 인자와 `package.xml` 의존성을 함께 확인한다.
