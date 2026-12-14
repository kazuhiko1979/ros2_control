# 自作コントローラーをモックで試す

[登録したプラグイン](36-custom-controller-plugin.md)を `my_arm_controller` として [既存のコントローラー設定](../src/my_robot_bringup/config/my_robot_controllers.yaml) に追加した。対象は `arm_joint1` と `arm_joint2` の `position`。講義の最終例に合わせ、更新は `50 Hz`、係数は `0.05` とした。

XML版・Python版のlaunchで `arm_controller` を指定すると、アームを担当するコントローラーが切り替わる。2つのアーム用コントローラーは同じ角度指令インターフェースを使うため、起動するのは選んだ1つ。引数を省略すると従来の `arm_joints_controller` を使う。

## 手順

端末AでWSL 2、Ubuntu 24.04、ROS 2 Jazzyのワークスペースのルートから実行する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-up-to my_robot_bringup --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
ros2 launch my_robot_bringup my_robot.launch.xml \
  arm_controller:=my_arm_controller use_real_hardware:=false \
  use_real_arm_hardware:=false use_rviz:=false
```

Python版を試すときは `my_robot.launch.py` に置き換える。RVizで見るときは `use_rviz:=false` を外す。

端末Bで同じ環境を読み込み、コントローラーと購読トピックを確認してから指令を送る。

```bash
source /opt/ros/jazzy/setup.bash
source "$HOME/project/workspaces/ros2_control/install/setup.bash"
ros2 control list_controllers
ros2 topic info /my_arm_controller/joints_command
ros2 topic pub --once /my_arm_controller/joints_command \
  example_interfaces/msg/Float64MultiArray '{data: [0.8, 0.4]}'
```

途中の角度も見るには、指令を送る前に端末Cで同じ環境を読み込み、`ros2 topic echo /joint_states sensor_msgs/msg/JointState` を起動する。各関節が目標までの差の5%ずつ進む指令を受ける。たとえば関節1が `0 rad` で目標が `0.8 rad` なら、最初の指令は `0.04 rad`。同じ送信コマンドで `[0.0, 0.0]` を送れば元に戻る。

係数は1回の更新に対する割合なので、係数が同じでも更新頻度が高いほど、同じ時間内に目標へ近づく回数が増える。講義の `5 Hz / 0.75` は途中の変化を見やすくする例で、ここでは他のコントローラーと共有する更新頻度を `50 Hz` に設定している。

## 確認結果

- 関連4パッケージのビルドに成功した。
- XML版・Python版ともに、台車とアームのモックを読み込み、自作コントローラー、差動二輪コントローラー、関節状態ブロードキャスターが `active` になった。
- 両版で `[0.8, 0.4]` を送ると、`/joint_states` に途中の角度が現れ、各関節が目標との差 `0.02 rad` 以内まで近づいた。`[0.0, 0.0]` を送ると両関節が0付近へ戻った。要素数が1つの配列と `NaN` を含む指令は無視された。
- XML版では `arm_controller` を省略すると、従来のアーム用コントローラーが起動することも確認した。

検証はモックで画面を開かずに行った。RVizの目視とXL330実機での動作は未確認。
