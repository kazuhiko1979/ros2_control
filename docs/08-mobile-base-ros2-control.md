# 移動台車の URDF に ros2_control を追加する

[前回の URDF 表示](07-mobile-base-urdf.md) に続き、左右の駆動輪を `ros2_control` から扱えるようにする。台車の形状と関節は `mobile_base.xacro`、制御用の設定は `mobile_base.ros2_control.xacro` に置き、`my_robot.urdf.xacro` から両方を読み込む。

## モックと車輪インターフェース

- `<ros2_control>` の名前は `MobileBaseHardwareInterface`。左右の車輪を1つのハードウェアコンポーネントで扱うため、型は `system`。
- `<hardware>` には `mock_components/GenericSystem` を指定する。`calculate_dynamics=true` にすると、モックは速度指令に基づいて車輪の位置を積分できる。 [Jazzy のモックコンポーネント](https://control.ros.org/jazzy/doc/ros2_control/hardware_interface/doc/mock_components_userdoc.html)
- 左右の `<joint>` は `<hardware>` と同じ階層に置く。名前はモデル側の `base_right_wheel_joint` と `base_left_wheel_joint` に揃える。固定キャスターは駆動輪の設定に含めない。

| インターフェース | 左右の車輪で公開する値 |
|---|---|
| 指令 `velocity` | 車輪に与える目標角速度（rad/s） |
| 状態 `velocity` | 車輪の角速度（rad/s） |
| 状態 `position` | 車輪の回転角度（rad） |

Jazzy の `diff_drive_controller` がオドメトリの計算に使う状態は、既定では `position`。`position_feedback=false` にすると `velocity` を使う。今回の構成はどちらの状態も公開する。 [Jazzy の差動二輪コントローラー](https://control.ros.org/jazzy/doc/ros2_controllers/diff_drive_controller/doc/userdoc.html)

## 実行と確認

Ubuntu 24.04.5 LTS（x86_64）、ROS 2 Jazzy で確認した。ワークスペースのルートでビルドし、インストールされた Xacro を展開する。

```bash
colcon build --packages-select my_robot_description --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
xacro "$(ros2 pkg prefix --share my_robot_description)/urdf/my_robot.urdf.xacro" > /tmp/mobile-base.urdf
```

動作確認では、一時ファイルに展開した URDF を Robot State Publisher に読み込ませ、別プロセスで Controller Manager を起動した。起動コマンドはそれぞれ別のターミナルで実行する。

```bash
ros2 run robot_state_publisher robot_state_publisher /tmp/mobile-base.urdf
ros2 run controller_manager ros2_control_node --ros-args -p update_rate:=50
```

| 確認 | 期待する結果 | 実際の結果 |
|---|---|---|
| `colcon build` と `xacro` | パッケージをビルドでき、URDF に制御設定が入る | 1パッケージのビルドに成功し、展開した URDF に左右輪の設定があった |
| `ros2 control list_hardware_components` | モックが読み込まれ、`active` になる | `MobileBaseHardwareInterface` が `active`、読み書き周期は検証用に指定した 50 Hz |
| `ros2 control list_hardware_interfaces` | 左右それぞれに速度指令と位置・速度の状態が出る | 左右の速度指令が `available`・`unclaimed`。状態インターフェースは合計4件 |

検証では一時ディレクトリをログ先にし、ローカルの ROS ドメインを分けて起動した。今回はモックの読み込みとインターフェースの公開まで確認した。差動二輪コントローラーの設定と速度指令による動作確認は次の実習で行う。
