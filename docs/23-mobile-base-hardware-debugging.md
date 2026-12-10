# 実機を動かしながらハードウェアをデバッグする

[前回](22-mobile-base-real-hardware-launch.md)はモックで起動と指令経路を確認した。この実習では、実機で問題が起きたときに、ROS 2 の指令・状態とモーターの動きを分けて確かめる。講義で扱ったのは、停止中に速度値がわずかに揺れる問題と、左右のモーターが同じ向きに回る問題。

## 全体の切り分け

指令とフィードバックを同時に見ると、問題がどの層にありそうか判断しやすい。

```text
キーボード
    ↓ TwistStamped
diff_drive_controller
    ↓ 左右の目標速度
ハードウェアインターフェース write()
    ↓ ドライバー
モーター
    ↓ エンコーダーの速度
ハードウェアインターフェース read()
    ↓ 車輪の状態
diff_drive_controller / joint_state_broadcaster
```

- `write()` に来る指令が想定どおりか確認する。
- `read()` で得る実速度・位置が、モーターの動きと合っているか確認する。
- ROS 上の TF と実際の左右の回転方向を比べる。

## インターフェース名を表示する

名前のタイプミスを疑うときは、`on_configure()` で `info_.joints` のコマンド・状態インターフェース名をログに出す。URDF の `<ros2_control>` に書いた名前と一致する必要がある。

```cpp
for (const auto & joint : info_.joints) {
  for (const auto & interface : joint.command_interfaces) {
    RCLCPP_INFO(get_logger(), "command interface: %s/%s",
      joint.name.c_str(), interface.name.c_str());
  }
  for (const auto & interface : joint.state_interfaces) {
    RCLCPP_INFO(get_logger(), "state interface: %s/%s",
      joint.name.c_str(), interface.name.c_str());
  }
}
```

このワークスペースの URDF では、指令は左右の `velocity`、状態は左右それぞれの `velocity` と `position`。ログに出る名前と `get_command()` / `set_state()` に渡す名前を照合する。Jazzy では `on_init(params)` から基底クラスを呼ぶと、`params.hardware_info` が基底クラスの `info_` に保存される。この例のように `on_configure()` から `info_.joints` を参照できる。

## read と write を一時的に記録する

`read()` ではドライバーから読んだ左右の速度と、更新した位置を記録する。`write()` では `get_command()` から取った目標速度を記録する。ログが多すぎる場合、controller manager の `update_rate` を一時的に下げる。観察が終わったら診断ログを外し、通常の制御周期（この設定では 50 Hz）に戻す。

```text
write: left command=..., right command=...
read:  left velocity=..., right velocity=...
read:  left position=..., right position=...
```

指令が正しいのに実速度が出ない場合は、ハードウェア通信・モーター設定を調べる。実速度が正しいのに TF が違う場合は、単位、符号、関節名や車輪寸法の対応を調べる。実機を動かさずに確認できる範囲はログとモックまでで、モーターの回転方向は実機で確認する。

## 講義で行ったモーター固有の補正

講義では XL330 の停止中に `0.02 rad/s` 程度の値が読めたため、絶対値が `0.03 rad/s` 未満ならゼロとして扱った。これはセンサーの小さな揺れを停止とみなす「デッドバンド」処理。

```cpp
if (std::abs(left_speed) < 0.03) {
  left_speed = 0.0;
}
```

さらに、台車を前進させる指令で左右モーターが同じ物理方向に回ったため、講義の組み立てでは右側の速度に `-1` を掛けた。読んだ速度にも同じ符号補正を適用し、ROS 側の車輪状態と実際の向きを揃えた。

```cpp
// right command sent to the motor
driver_->setTargetVelocityRadianPerSec(right_motor_id_, -right_speed);

// right velocity read from the motor
const double right_speed = -driver_->getVelocityRadianPerSec(right_motor_id_);
```

これらの `0.03` と右側の符号反転は、講義で使った個体・配線・取り付け向けの例。別のモーターや左右を逆に取り付けた台車に、そのまま適用してはいけない。まず低速で片側ずつ確認し、実測に基づいて値と向きを決める。デッドバンドを大きくしすぎると、本当に遅い速度指令までゼロにしてしまう。

## 動作確認の順番

### 1. モックで ROS の指令・状態経路を確かめる

モックは、実モーターも自作ハードウェアインターフェースも使わず、controller manager とコントローラー、トピック、オドメトリの流れを確認するためのもの。まずワークスペースのルートでビルドし、端末Aで起動する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
ros2 launch my_robot_bringup my_robot.launch.xml use_rviz:=false
```

起動コマンドを実行した端末Aはそのままにする。別の端末Bを開き、同じワークスペースを source して状態を確認する。

```bash
cd "$HOME/project/workspaces/ros2_control"
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 control list_hardware_components
ros2 control list_controllers
```

`MobileBase` のプラグインが `mock_components/GenericSystem`、状態が `active` で、`diff_drive_controller` と `joint_state_broadcaster` も `active` なら起動できている。

次に、端末Bで指令を一定時間送り続ける。これはキーボード配列や Shift の状態に左右されず、差動二輪が使う前進速度 `linear.x` と旋回速度 `angular.z` を直接テストする方法。

```bash
ros2 topic pub --rate 10 /diff_drive_controller/cmd_vel geometry_msgs/msg/TwistStamped \
  '{header: auto, twist: {linear: {x: 0.1}, angular: {z: 0.0}}}'
```

この送信を動かしたまま、端末Cを開いて状態を確認する。

```bash
cd "$HOME/project/workspaces/ros2_control"
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 topic echo /joint_states sensor_msgs/msg/JointState --once
```

`name` に左右の車輪関節があり、`velocity` に前進に対応する値、`position` に数値が表示されれば関節状態が配信されている。続けてオドメトリも確認する。

```bash
ros2 topic echo /diff_drive_controller/odom nav_msgs/msg/Odometry --once
```

前進指令中なら `twist.twist.linear.x` が正の値になり、`pose.pose.position.x` が前進に応じて増えるのが目安。値はモックの設定や確認したタイミングによって変わる。確認後は端末Bで `Ctrl+C` を押して指令送信を止め、端末Aで `Ctrl+C` を押して launch を終了する。

キーボードでも試す場合は、別端末で teleop を起動して、小文字 `i` で前進、`,` で後退、`j` と `l` で旋回、`k` で停止する。`linear.y` が変わる場合は横移動モードになっている可能性がある。差動二輪では `linear.x` と `angular.z` を確認する。

`Velocity command timed out. Braking.` は一定時間新しい指令が届かないときにコントローラーが停止する通知。指令を送っていない間に出ることがある。

### 2. 実機で指令・状態・回転方向を照合する

モックを止め、実機モードにする。車輪を床から浮かせて、障害物のない状態で短時間・低速から試す。

```bash
ros2 launch my_robot_bringup my_robot.launch.xml use_real_hardware:=true use_rviz:=false
```

次の3点を照合する。

1. `write()` の左右指令が、前進・後退・旋回に対応する期待値か。
2. `read()` の左右速度が指令に追従しているか。指令ゼロのとき微小な値だけなら、実測からデッドバンドを検討する。
3. 前進指令で左右の車輪が台車を前へ進める向きに回るか。片輪が逆なら、取り付け・配線・符号を確認する。

修正後は前進・後退・左右旋回をそれぞれ短く試す。RViz の `odom` 上の移動方向と、実際の台車の動きが合えば、指令とフィードバックの符号が揃っている。

## このワークスペースで確認できている範囲

確認環境は WSL 2、Ubuntu 24.04、ROS 2 Jazzy。直近のユーザー実行ログでは、4パッケージのビルド、Xacro のモック・実機プラグイン展開、モック `MobileBase` と2コントローラーの有効化を確認した。`/diff_drive_controller/cmd_vel` では停止値と `linear.x: 0.5` の前進指令を受信した。teleop の別操作では `linear.y` の値も出ており、これは差動二輪の横移動検証にはならない。上記の固定値 `0.1 m/s` による `/joint_states` とオドメトリ確認は手順として記載したもので、今回のユーザー実行結果としては未確認。

モックで確認できるのは、モックコンポーネント、コントローラー、指令トピック、関節状態、オドメトリの連携まで。モックは自作ハードウェアインターフェースとドライバーを通らないため、`read()` / `write()` のログ、シリアル通信、停止中の実モーターの揺れ、左右モーターの実際の回転方向は検証できない。

現在の [ハードウェアインターフェース実装](../src/my_robot_hardware/src/mobile_base_hardware_interface.cpp) には、この講義で示した `0.03 rad/s` のデッドバンドと右モーターの符号反転はまだ入っていない。また、実機 XL330 での今回のデバッグ結果は未確認。実機を使う場合は、先に実際の読み取り値と回転方向を記録してから、必要な補正だけを加える。
