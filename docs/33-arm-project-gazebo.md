# ボーナス　Gazeboで台車とアームを動かす

[Step 6](32-arm-project-step-6.md) までの台車・アームのコントローラーを、Gazebo Harmonicの物理シミュレーションでも使う。台車は速度指令、アームは角度指令を、これまでと同じROS 2トピックで受け取る。[ROS 2 JazzyとGazeboの対応](https://gazebosim.org/docs/harmonic/ros_installation/)

## Gazebo用の構成

- 台車とアームの共通モデルに衝突形状と慣性を追加した。質量はシミュレーション用の仮定値。駆動輪は表示上は円柱、接触判定では球を使う。固定キャスターの接触摩擦は小さく設定した。
- [Gazebo用Xacro](../src/my_robot_description/urdf/my_robot.gazebo.urdf.xacro) は、車輪2つとアーム2関節を一つの `GazeboSystem` にまとめる。Gazeboのプラグインが Controller Manager を起動し、[既存のコントローラーYAML](../src/my_robot_bringup/config/my_robot_controllers.yaml) を読む。[Jazzyのgz_ros2_controlガイド](https://control.ros.org/jazzy/doc/gz_ros2_control/doc/index.html)
- [Gazebo用launch](../src/my_robot_bringup/launch/my_robot_gazebo.launch.xml) は空のワールドにロボットを配置し、3つのコントローラーを有効にする。ブリッジはGazeboの `/clock` をROS 2へ渡す。速度・角度指令と関節状態はROS 2側のコントローラーが扱う。

## ビルドと起動

ROS 2 JazzyのUbuntu端末で実行する。

```bash
sudo apt install ros-jazzy-ros-gz ros-jazzy-gz-ros2-control
cd "$HOME/project/workspaces/ros2_control"
source /opt/ros/jazzy/setup.bash
colcon build --packages-up-to my_robot_bringup --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
ros2 launch my_robot_bringup my_robot_gazebo.launch.xml
```

画面を開かずに試す場合は最後の行を次に置き換える。

```bash
ros2 launch my_robot_bringup my_robot_gazebo.launch.xml use_rviz:=false 'gz_args:=-s -r empty.sdf'
```

## 指令を送って確認する

別のWSL端末でも同じワークスペースの環境を読み込む。

```bash
source /opt/ros/jazzy/setup.bash
source "$HOME/project/workspaces/ros2_control/install/setup.bash"
ros2 control list_hardware_components
ros2 control list_controllers
ros2 topic echo /clock --once

ros2 topic pub --once /arm_joints_controller/commands std_msgs/msg/Float64MultiArray \
  '{data: [0.4, 0.3]}'
```

`GazeboSystem` とコントローラー3つが `active` になり、`/joint_states` のアーム2関節が目標角度に近づく。台車を試すには、Gazeboの時刻を付けた速度指令を送る。

```bash
ros2 topic pub --use-sim-time --rate 10 --times 20 \
  /diff_drive_controller/cmd_vel geometry_msgs/msg/TwistStamped \
  '{header: auto, twist: {linear: {x: 0.2}}}'
gz model -m my_robot -p
```

キーボードで操作する場合も `use_sim_time:=true` を設定する。

```bash
ros2 run teleop_twist_keyboard teleop_twist_keyboard --ros-args \
  -r cmd_vel:=/diff_drive_controller/cmd_vel -p stamped:=true -p use_sim_time:=true
```

## 確認結果

WSL 2、Ubuntu 24.04、ROS 2 Jazzy、Gazebo Harmonicの画面なしの環境で確認した。未導入だった `gz_ros2_control` はROS公式のDebianパッケージを一時フォルダに展開して検証に使った。

- 関連3パッケージのビルドに成功。XacroをSDFへ変換し、4つの可動関節とキャスターの摩擦設定を確認。
- `/clock` を受信し、コントローラー3つが有効になった。
- アームに `[0.4, 0.3]` radを送り、両関節とも目標との差が `0.03 rad` 未満になった。
- 台車に `0.2 m/s` を指令し、Gazeboが報告するモデルの位置が約 `0.16 m` 前進した。
- 続けて `0.6 rad/s` の旋回指令を送り、Gazeboが報告する台車の向きが約 `0.42 rad`（24度）変わった。

GazeboとRVizのGUIでの目視は未実施。
