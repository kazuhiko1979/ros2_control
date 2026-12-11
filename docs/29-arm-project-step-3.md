# Step 3　モックでアームに角度指令を送る

[Step 2](28-arm-project-step-2.md) の `arm_joints_controller` を、既存のXML版・Python版のlaunchで起動する。1つの `spawner` がアーム、台車、関節状態配信の3つのコントローラーを有効にする。

## 起動と確認

端末Aで、WSL 2のワークスペースのルートから実行する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-up-to my_robot_bringup --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
ros2 launch my_robot_bringup my_robot.launch.xml use_real_hardware:=false use_rviz:=false
```

Python版は `my_robot.launch.py` を指定する。RVizで見る場合は `use_rviz:=false` を外す。

端末Aを起動したまま、同じWSLの端末Bで次を実行する。

```bash
cd "$HOME/project/workspaces/ros2_control"
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 control list_hardware_components
ros2 control list_controllers
ros2 topic info /arm_joints_controller/commands

ros2 topic pub --once /arm_joints_controller/commands std_msgs/msg/Float64MultiArray \
  '{data: [0.4, 0.4]}'
ros2 topic echo /joint_states sensor_msgs/msg/JointState --once

ros2 topic pub --once /arm_joints_controller/commands std_msgs/msg/Float64MultiArray \
  '{data: [1.4, 0.3]}'
ros2 topic echo /joint_states sensor_msgs/msg/JointState --once
```

`MobileBase` と `Arm` はどちらもモック。3つのコントローラーが `active` なら、アームに角度を送れる。配列の先頭が `arm_joint1`、次が `arm_joint2` の目標角度（rad）。`/joint_states` では `name` と `position` の同じ位置を照らし合わせる。両関節の設定範囲は `0〜π/2 rad`。

TFも確認する場合は `ros2 run tf2_ros tf2_echo arm_base_link forearm_link` を実行する。この変換は関節1の角度に応じて変わる。モックは受け取った目標角度を状態に反映するため、RVizでは姿勢がすぐ切り替わる。

## 確認結果

WSL 2、Ubuntu 24.04、ROS 2 Jazzy で関連3パッケージのビルドに成功した。分離したローカルROSドメインでXML版とPython版をそれぞれ起動し、次を確認した。

| 確認項目 | 両版の結果 |
|---|---|
| ハードウェアとコントローラー | モック2つとコントローラー3つが `active` |
| `/joint_states` | 左右の車輪を含む関節状態が配信され、アーム2関節の位置が `[0.4, 0.4]`、続いて `[1.4, 0.3]` と指令に一致 |
| `/tf` | `arm_base_link → forearm_link` の回転が両方の指令で関節1の角度に一致 |

検証時はRVizを無効にした。実機とRVizの目視確認は未実施。
