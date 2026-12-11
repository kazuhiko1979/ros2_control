# Step 6　アームを実機プラグインへ切り替える

[Step 5](31-arm-project-step-5.md) で登録したアーム用プラグインを、XML版・Python版のlaunchから選択できるようにした。アーム実機の設定値は、[アームのXacro](../src/my_robot_description/urdf/arm.ros2_control.xacro) で関節1がモーター ID `10`、関節2が `20`、接続先が `/dev/ttyACM0`。接続環境が異なる場合はここを更新する。

| 起動引数 | 台車 | アーム |
|---|---|---|
| 省略 | モック | モック |
| `use_real_arm_hardware:=true arm_read_only:=true` | モック | 実機の角度を読み取る。トルクを解除し、目標角度の書き込みを止める |
| `use_real_arm_hardware:=true` | モック | 実機を位置モードで制御する |
| `use_real_hardware:=true` | 実機 | モック |

実機の指定が両方とも `true` なら、アームを優先し、台車をモックにする。共有するシリアルポートを2つのインターフェースから同時に開くのを避けるため。

## 実機なしで角度指令を確かめる

端末Aで、台車とアームを両方モックで起動する。以下のコマンドはビルド済みのワークスペースのルートから実行する。

```bash
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 launch my_robot_bringup my_robot.launch.xml \
  use_real_hardware:=false use_real_arm_hardware:=false use_rviz:=false
```

同じWSLの端末Bでも上の2行の `source` を実行する。`ros2 control list_hardware_components` と `ros2 control list_controllers` で、モック2つとコントローラー3つが `active` になっていることを確認する。次に、角度を1関節ずつ変える。

```bash
ros2 topic pub --once /arm_joints_controller/commands std_msgs/msg/Float64MultiArray \
  '{data: [0.4, 0.0]}'
ros2 topic echo /joint_states sensor_msgs/msg/JointState --once
```

`name` と `position` を同じ順番で照合すると、`arm_joint1` が `0.4 rad`、`arm_joint2` が `0.0 rad` になる。同じ手順で `[0.4, 0.3]` を送り、関節2だけが変わることを確認する。最後に `[0.0, 0.0]` で両関節を元に戻す。姿勢を画面で見る場合は、端末Aの起動コマンドから `use_rviz:=false` を外す。

この確認で追える経路は、トピックの指令 → アーム用コントローラー → モック → `/joint_states` とTF。XL330との通信、実機の原点、トルク解除は実機で確認する。

## スライダーでアームを手動で曲げる

モーターを手で回して姿勢が変わる様子に相当する操作は、Joint State Publisher GUI のスライダーで試せる。先に `my_robot_bringup` を `Ctrl+C` で終了する。表示用GUIと制御用のブロードキャスターは、どちらも `/joint_states` に配信するため。

```bash
cd "$HOME/project/workspaces/ros2_control"
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 launch my_robot_description display.launch.xml
```

1. `arm_joint1` を動かすと、前腕とその先の部分が一緒に動く。
2. `arm_joint1` を固定したまま `arm_joint2` を動かすと、前腕と先端の間の角度だけが変わる。
3. `Center` で初期姿勢に戻す。

RVizの Fixed Frame は `base_footprint`。この方法ではGUIが仮の関節角度を直接配信し、Robot State Publisher がTFに変換する。上のトピック指令の検証では、コントローラーとモックを通る経路を確認できる。

同じWSL 2・Jazzyの環境でGUIのスライダーを画面外で操作し、0度から関節1を約45度、続いて関節2を約90度に変え、最後に両方を0度へ戻した。`/joint_states` と両関節のTFが各姿勢に一致した。RVizでの目視は未実施。

## 最初は角度の読み取りから

WSL 2のワークスペースのルートでビルドする。初回の実機確認はモーターをアームの機構から外した状態で行い、接続したモーターのIDと、WSLから見えるポートを確認する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-up-to my_robot_bringup --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
ros2 launch my_robot_bringup my_robot.launch.xml \
  use_real_arm_hardware:=true arm_read_only:=true use_rviz:=false
```

別の端末でも環境を読み込み、`ros2 control list_hardware_components` で `Arm` が実機プラグイン、`MobileBase` がモックになっていることを確認する。トルク解除のログを確認したら、`ros2 topic echo /joint_states` で手動で動かした軸の角度が変わるか見る。必要なら `ros2 run tf2_ros tf2_echo arm_base_link forearm_link` で関節1のTFも確認できる。読み取り診断では範囲外の現在角度も表示する。実機制御に切り替える前に、関節の原点と角度範囲を照合する。

## 位置指令を確認する

読み取り用のlaunchを終了してから、`arm_read_only:=true` を外して起動する。起動直後の目標角度は実測角度で初期化する。軸が保持されていることを確認してから、現在の姿勢に近い目標角度を片側ずつ送り、実際の回転方向と `/joint_states` を照合する。指令の形式は [Step 3](29-arm-project-step-3.md) と同じで、単位はラジアン。

実機モードの起動後は、別の端末から状態と指令先を確認できる。

```bash
ros2 control list_controllers
ros2 control list_hardware_interfaces
ros2 topic info /arm_joints_controller/commands
```

制御は50 Hz。オーバーランが続く場合は、通信と制御処理が1周期の20 msに収まっているかを調べる。一時的に周波数を下げて切り分けるときは `controller_manager.update_rate` を変更する。

## 確認結果

WSL 2、Ubuntu 24.04、ROS 2 Jazzy で関連3パッケージのビルドが成功した。Xacroを展開し、両方モック、台車のみ実機、アームのみ実機、実機の両方を指定したときのアーム優先を確認した。

### モック検証

分離したローカルROSドメインでXML版とPython版を起動し、どちらもモック2つとコントローラー3つが `active` になった。

| 送った角度（rad） | 両版の観測結果 |
|---|---|
| `[0.4, 0.0]` | 関節1が `0.4`、関節2が `0.0`。前腕のTFが関節1の角度に対応 |
| `[0.4, 0.3]` | 関節2だけが `0.3` に変化。前腕のTFは関節1の `0.4` に対応したまま |
| `[0.0, 0.0]` | 両関節が `0.0` に戻り、前腕のTFも初期姿勢に戻った |

角度は `/joint_states`、前腕の回転は `/tf` で確認した。検証時はRVizを無効にした。

### 実機指定・未接続での確認

台車のモックとアーム用の実機プラグインが読み込まれ、アームの初期化に成功した。その後、`/dev/ttyACM0` が存在しないためポートを開けず、アームは有効化されなかった。実機の角度読み取り、トルク解除、位置指令での動作は未確認。
