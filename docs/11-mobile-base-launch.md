# 移動台車を launch でまとめて起動する

[前回の実習](10-diff-drive-controller.md) で別々に起動した Robot State Publisher、Controller Manager、コントローラー2つ、RViz を1つのコマンドで立ち上げる。講座に合わせて XML 版と Python 版を用意した。

## 起動するもの

| 起動するもの | 役割 |
|---|---|
| Robot State Publisher | Xacro から生成した URDF を `/robot_description` に配信し、`/joint_states` から車体と車輪の TF を更新する |
| Controller Manager | URDF と `my_robot_controllers.yaml` を読み込み、モックの車輪を制御する |
| `spawner` | `joint_state_broadcaster` と `diff_drive_controller` をロードして有効にする。両方の起動を終えると自動で終了する |
| RViz | `odom` を基準にモデルを表示する。台車が出発点からどう動くかを確認できる |

車輪の状態は `joint_state_broadcaster` が配信する。キーボード操作は端末からキーを入力するため、別ターミナルで起動する。 [Controller Manager と spawner](https://control.ros.org/jazzy/doc/ros2_control/controller_manager/doc/userdoc.html)

## ビルドと起動

Ubuntu 24.04.5 LTS（x86_64）、ROS 2 Jazzy で確認した。手動で起動した前回のノードが残っている場合は、元のターミナルから `Ctrl+C` で終了する。

```bash
cd "$HOME/project/workspaces/ros2_control"
source /opt/ros/jazzy/setup.bash
colcon build --packages-up-to my_robot_bringup --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
ros2 launch my_robot_bringup my_robot.launch.xml
```

Python 版を試す場合は、先に XML 版を終了してから `ros2 launch my_robot_bringup my_robot.launch.py` を実行する。画面のない環境では、どちらもコマンドの末尾に `use_rviz:=false` を付ける。

## 別ターミナルから確認する

```bash
source "$HOME/project/workspaces/ros2_control/install/setup.bash"
ros2 control list_controllers
ros2 topic info /diff_drive_controller/cmd_vel
```

両コントローラーが `active` で、速度指令のメッセージ型が `geometry_msgs/msg/TwistStamped` なら準備完了。

キーボードで動かす場合は以下を実行する。操作はターミナルにフォーカスを合わせ、`i` で前進、`k` で停止。パッケージの導入方法は [キーボード操作の手順](10-diff-drive-controller.md#6-rviz-を見ながらキーボードで操作する) を参照。

```bash
ros2 run teleop_twist_keyboard teleop_twist_keyboard --ros-args \
  -r cmd_vel:=/diff_drive_controller/cmd_vel -p stamped:=true
```

接続を図で確認する場合は、さらに別ターミナルでワークスペースを読み込み、`ros2 run rqt_graph rqt_graph` を起動する。`/joint_states` はブロードキャスターから Robot State Publisher に流れる。`/tf` では Robot State Publisher が車体・車輪の変換を、差動二輪コントローラーが `odom → base_footprint` を配信する。

## 動作確認の結果

| 確認 | 期待する動作 | 実際の結果 |
|---|---|---|
| `colcon build` と両版の `ros2 launch` | 起動ファイルをインストールし、モックとコントローラー2つが動く | 2パッケージをビルドし、両版でコントローラーが有効になった |
| 車体に 0.20 m/s の直進を指令 | 半径 0.10 m の両輪が 2.0 rad/s で回り、台車の推定位置が前進する | `/joint_states` と `/diff_drive_controller/odom` で確認 |
| TF | `odom → base_footprint` を受信できる | `/tf` で確認 |
| RViz | 標準起動では RViz が開き、`use_rviz:=false` では制御だけを起動できる | 両版で RViz の初期化ログを確認。XML 版の RViz 無効時にも直進、オドメトリ、TF を確認 |

直進の検証では、分離したローカル ROS ドメインで以下を実行した。送信コマンドを実行したまま、別ターミナルで状態を受信する。

```bash
ros2 topic pub --rate 10 /diff_drive_controller/cmd_vel geometry_msgs/msg/TwistStamped \
  '{header: auto, twist: {linear: {x: 0.2}}}'
```

```bash
ros2 topic echo /joint_states sensor_msgs/msg/JointState --once --no-lost-messages
ros2 topic echo /diff_drive_controller/odom nav_msgs/msg/Odometry --once --no-lost-messages
ros2 topic echo /tf tf2_msgs/msg/TFMessage --once --qos-durability volatile --no-lost-messages \
  --filter 'any(t.header.frame_id == "odom" and t.child_frame_id == "base_footprint" for t in m.transforms)'
```

RViz と rqt_graph の画面は目視していない。キーボード操作は前回の実習で検証した。
