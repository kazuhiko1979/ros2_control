# 差動二輪コントローラーを設定する

[関節状態の配信](09-joint-state-broadcaster.md) に続き、`my_robot_controllers.yaml` に `diff_drive_controller/DiffDriveController` を追加する。`controller_manager.ros__parameters` にプラグインの型を登録し、同じインスタンス名の `diff_drive_controller.ros__parameters` に車輪やオドメトリの設定を書く。 [Jazzy の差動二輪コントローラー](https://control.ros.org/jazzy/doc/ros2_controllers/diff_drive_controller/doc/userdoc.html)

## URDF から値を決める

| 設定 | この台車での値 |
|---|---|
| `left_wheel_names` / `right_wheel_names` | `base_left_wheel_joint` / `base_right_wheel_joint`。左右ともジョイント名を配列で指定する |
| `wheel_separation` | **0.45 m**。URDF で左右車輪の中心は `y = ±0.225 m`。車体幅 0.40 m に車輪幅 0.05 m を足した値 |
| `wheel_radius` | **0.10 m**。URDF の車輪半径 |
| `odom_frame_id` / `base_frame_id` | `odom` / `base_footprint` |
| `enable_odom_tf` | `true`。コントローラーが `odom → base_footprint` を配信する |
| `update_rate` / `publish_rate` | 制御ループは整数 `50` Hz、オドメトリと TF の配信設定は浮動小数点数 `50.0` Hz |
| 車体の速度制限 | 前後の並進は ±1.0 m/s、旋回は ±1.0 rad/s。Jazzy では `linear.x` と `angular.z` の速度の上限・下限を指定する |
| 共分散の対角成分 | 位置・姿勢の推定と速度の推定に、それぞれ公式資料の初期例 `[0.001, 0.001, 0.001, 0.001, 0.001, 0.01]` を使用。実機では計測データをもとに調整する |

Jazzy の既定値では `open_loop=false`、`position_feedback=true`。コントローラーは車体の目標速度から左右輪の角速度指令を計算し、車輪の位置フィードバックから車体の位置・姿勢と速度を推定する。`position_feedback=false` なら速度フィードバックを使う。Robot State Publisher が配信する `base_footprint → base_link → 車輪` の変換に、コントローラーの `odom → base_footprint` がつながる。 [Jazzy のインターフェースとパラメーター](https://control.ros.org/jazzy/doc/ros2_controllers/diff_drive_controller/doc/userdoc.html)

## ビルドから動作確認まで

この手順は Ubuntu 24.04.5 LTS（x86_64）、ROS 2 Jazzy のモック台車で確認した。前回の実習から Controller Manager、Robot State Publisher、表示用 launch が起動したままなら、元のターミナルで `Ctrl+C` を押して終了しておく。各ターミナルでは同じ ROS ドメインを使う。

### 1. ターミナル1でビルドし、Robot State Publisher を起動する

```bash
cd "$HOME/project/workspaces/ros2_control" &&
  source /opt/ros/jazzy/setup.bash &&
  colcon build --packages-up-to my_robot_bringup \
    --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3 &&
  source install/setup.bash &&
  description_share="$(ros2 pkg prefix --share my_robot_description)" &&
  robot_description="$(xacro "$description_share/urdf/my_robot.urdf.xacro")" &&
  ros2 run robot_state_publisher robot_state_publisher --ros-args \
    -p "robot_description:=$robot_description"
```

`Summary: 2 packages finished` と `Robot initialized` を確認し、起動したままにする。Xacro が生成した URDF を `robot_description` パラメーターに渡す。Controller Manager は Robot State Publisher が配信する `/robot_description` から台車の定義を受け取る。

### 2. ターミナル2で Controller Manager を起動する

```bash
source "$HOME/project/workspaces/ros2_control/install/setup.bash" &&
  bringup_share="$(ros2 pkg prefix --share my_robot_bringup)" &&
  controllers_yaml="$bringup_share/config/my_robot_controllers.yaml" &&
  ls -l "$controllers_yaml" &&
  ros2 run controller_manager ros2_control_node --ros-args \
    --params-file "$controllers_yaml"
```

YAML のパスとモック `MobileBaseHardwareInterface` の起動ログを確認し、このターミナルも起動したままにする。`Package not found` が出た場合は、ワークスペースの `install/setup.bash` をこのターミナルで読み込めているか確認する。

### 3. ターミナル3でコントローラーを有効化する

```bash
source "$HOME/project/workspaces/ros2_control/install/setup.bash" &&
  bringup_share="$(ros2 pkg prefix --share my_robot_bringup)" &&
  ros2 run controller_manager spawner joint_state_broadcaster diff_drive_controller \
    --param-file "$bringup_share/config/my_robot_controllers.yaml" &&
  ros2 control list_controllers
```

一覧で `joint_state_broadcaster` と `diff_drive_controller` の両方が `active` になれば準備完了。

```bash
ros2 node list
ros2 topic info /diff_drive_controller/cmd_vel
```

`ros2_control_node` は実行ファイル名、`/controller_manager` は起動後のノード名。速度指令のトピックは `geometry_msgs/msg/TwistStamped` 型で、古い指令を判定できるように送信時刻を含める。 [Jazzy の差動二輪コントローラー](https://control.ros.org/jazzy/doc/ros2_controllers/diff_drive_controller/doc/userdoc.html)

### 4. ターミナル3で速度を指令する

```bash
ros2 topic pub --rate 10 /diff_drive_controller/cmd_vel geometry_msgs/msg/TwistStamped \
  '{header: auto, twist: {linear: {x: 0.2}, angular: {z: 0.4}}}'
```

このコマンドは前進 0.20 m/s、旋回 0.40 rad/s の時刻付き指令を毎秒10回送る。確認中は送信を続ける。

### 5. ターミナル4で車輪速度・オドメトリ・TF を確認する

```bash
source "$HOME/project/workspaces/ros2_control/install/setup.bash"
ros2 topic echo /joint_states sensor_msgs/msg/JointState --once
ros2 topic echo /diff_drive_controller/odom nav_msgs/msg/Odometry --once
ros2 topic echo /tf tf2_msgs/msg/TFMessage --once \
  --filter 'any(t.header.frame_id == "odom" and t.child_frame_id == "base_footprint" for t in m.transforms)'
```

- `/joint_states` の `name` と同じ順番で `velocity` を読む。左輪は **約 1.10 rad/s**、右輪は **約 2.90 rad/s**。
- `/diff_drive_controller/odom` は `header.frame_id: odom`、`child_frame_id: base_footprint`。指令を送っている間は測定時刻に応じて `pose.pose` が変化する。
- `/tf` に `odom → base_footprint` が現れる。

TF の確認では、`frame_id: odom` と `child_frame_id: base_footprint` を含む変換が1件表示されれば成功。`Falling back to ... VOLATILE` は、配信元ごとの QoS 設定が異なるため、`ros2 topic echo` が新しいメッセージを受け取れる設定を選んだという通知。`A message was lost!!!` が表示された場合も、対象の変換が続けて表示されれば、この1件の受信確認は完了している。 [ROS 2 Jazzy の QoS 互換性](https://repo.test.ros2.org/en/jazzy/Concepts/Intermediate/About-Quality-of-Service-Settings.html)

`--once` を指定した確認コマンドは1件表示すると自動で終了する。速度指令の送信を止めるには、送信中のターミナル3で `Ctrl+C` を押す。停止後は同じ `/joint_states` の確認コマンドで、両輪の速度が `0.0` に戻るのを確認できる。

### 6. RViz を見ながらキーボードで操作する

ターミナル1と2を起動したまま、ターミナル3の `ros2 topic pub` を止める。ターミナル4で、講座の表示設定を使って RViz を起動する。

```bash
source "$HOME/project/workspaces/ros2_control/install/setup.bash" &&
  description_share="$(ros2 pkg prefix --share my_robot_description)" &&
  ros2 run rviz2 rviz2 -d "$description_share/rviz/urdf_config.rviz" -f odom
```

`-f odom` は RViz の **Global Options → Fixed Frame** を `odom` にする指定。出発地点に座標を固定するので、指令に合わせて台車が画面内を移動する。ここでは RViz を単独で開き、車輪の角度には `joint_state_broadcaster` が配信する値を使う。

`ros2 pkg prefix teleop_twist_keyboard` でパッケージが見つからない場合は、`sudo apt install ros-jazzy-teleop-twist-keyboard` で導入できる。ターミナル3で次のコマンドを実行する。 [teleop_twist_keyboard の使い方](https://index.ros.org/p/teleop_twist_keyboard/)

```bash
ros2 run teleop_twist_keyboard teleop_twist_keyboard --ros-args \
  -r cmd_vel:=/diff_drive_controller/cmd_vel -p stamped:=true
```

入力先は **RViz のウィンドウではなくターミナル3**。小文字の `i` で前進、`j` で左旋回、`l` で右旋回、`,` で後退、`k` で停止する。動きを続けるにはキーを押し続ける。終了はターミナル3で `Ctrl+C`。RViz を閉じて、ターミナル2、ターミナル1の順に終了する。

## 検証結果

分離したローカル ROS ドメインで、上の CLI 手順をビルドから停止確認まで実行した。速度上限は別途、モックに上限を超える指令を送って確認した。

| 確認項目 | 期待する動作 | 実際の結果 |
|---|---|---|
| ビルドと `spawner` | YAML がインストールされ、2つのコントローラーが有効化される | 2パッケージのビルド、両コントローラーの有効化に成功 |
| 並進 0.20 m/s、旋回 0.40 rad/s | 左輪 1.10、右輪 2.90 rad/s | `/joint_states` で左輪 1.10、右輪 2.90 rad/s を受信 |
| 並進 2.0 m/s、旋回 2.0 rad/s | 車体の上限を適用し、左輪 7.75、右輪 12.25 rad/s | `/joint_states` で左輪 7.75、右輪 12.25 rad/s を受信 |
| オドメトリと TF | `odom → base_footprint` が配信され、移動と共分散の設定が反映される | TF、前方への変位、設定した共分散を受信して確認 |
| 指令の送信停止 | 指令のタイムアウト後に車輪が停止する | `/joint_states` で両輪の速度が `0.0` に戻ることを確認 |
| キーボード操作と RViz | `i` で前進し、`k` で止まる | 公式パッケージを一時領域に展開し、仮想端末で検証。前進時に両輪が 5.0 rad/s になり、推定位置が前方に変化した。停止時は両輪 0.0 rad/s。RViz の起動をログで確認した |

動作確認はモックで行った。RViz 画面での動きの目視、実機での走行、共分散の調整は未実施。
