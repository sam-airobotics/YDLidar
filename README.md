# YDLidar (ROS 2)

Single ROS 2 package that bundles the **YDLidar SDK** and the **ROS 2 driver** to run a YDLIDAR and generate a map (SLAM).

## Contents
- `sdk/` — bundled YDLidar-SDK (built automatically with the package, no separate SDK install required)
- `src/` — ROS 2 driver node (`ydlidar_node`) publishing `sensor_msgs/LaserScan` on `/scan`
- `launch/` — launch files for scan, scan+RViz, and mapping (slam_toolbox / cartographer)
- `params/` — lidar and slam_toolbox parameter files
- `config/ydlidar_cartographer.lua` — Cartographer configuration

## Dependencies
- ROS 2 Humble or Jazzy (Ubuntu 22.04 / 24.04)
- Build/ROS deps (rclcpp, sensor_msgs, tf2_ros, rviz2, slam_toolbox, cartographer_ros, colcon, rosdep, etc.)

Install missing dependencies automatically (Humble/Jazzy):
```bash
./scripts/install_deps.sh          # install missing
./scripts/install_deps.sh --check  # check only
```

## Build
```bash
# from your ROS 2 workspace root (this folder as src/ydlidar or copy ydlidar into your ws src)
colcon build --symlink-install --packages-select ydlidar
source install/setup.bash
```

## Run the lidar (scan only)
```bash
ros2 launch ydlidar ydlidar_launch.py
```

With RViz:
```bash
ros2 launch ydlidar ydlidar_launch_view.py
```

Use a specific model params file (e.g. X4, G4, etc. from `params/`):
```bash
ros2 launch ydlidar ydlidar_launch.py params_file:=<path-to-params>.yaml
```

## Run lidar + mapping (generate a map)

### Option A: slam_toolbox (online_async)
```bash
ros2 launch ydlidar ydlidar_mapping_launch.py
```
Launches the driver, a static `base_link -> laser_frame` TF, and `slam_toolbox` (`async_slam_toolbox_node`). Move the lidar (or the platform carrying it) to build the map. Disable RViz with `use_rviz:=false`. For a lidar-only setup an identity `odom -> base_link` TF is published (`publish_odom_tf:=false` if your robot provides odometry).

Save the map:
```bash
ros2 run nav2_map_server map_saver_cli -f ~/my_map
```

### Option B: Cartographer
```bash
ros2 launch ydlidar ydlidar_cartographer_launch.py
```
Launches the driver, `cartographer_node`, and `cartographer_occupancy_grid_node` (publishes `/map`). Cartographer config: `config/ydlidar_cartographer.lua` (`tracking_frame`/`published_frame` = `laser_frame`/`base_link`, `use_odometry=false`, `provide_odom_frame=true`).

Save the map:
```bash
ros2 run nav2_map_server map_saver_cli -f ~/my_map
```

## Parameters
Edit `params/ydlidar.yaml` (or the model-specific file) for your lidar: `port`, `baudrate`, `lidar_type`, `device_type`, `sample_rate`, `frequency`, `angle_min/max`, `range_min/max`, etc. See `details.md` for per-model values.

## Notes
- slam_toolbox mapping publishes a static identity `odom -> base_link` TF for lidar-only use (no wheel odometry). For a mobile robot with real odometry, set `publish_odom_tf:=false` and provide your robot's odom->base_link transform.
- Cartographer is configured with `provide_odom_frame=true` and `use_odometry=false` for a lidar-only setup; tune `config/ydlidar_cartographer.lua` (ranges/frames) for your model.
- Serial port alias (optional): `sudo sh $(ros2 pkg prefix ydlidar)/share/ydlidar/startup/initenv.sh` then replug the lidar.
- Launches use `static_transform_publisher` positional args compatible with both Humble and Jazzy.
