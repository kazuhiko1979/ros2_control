# Step 1　アームの位置インターフェースを宣言する

[Step 0](26-arm-project-step-0.md) で取り付けた2関節アームを、ros2_control から扱えるようにする。メインのXacroから [arm.ros2_control.xacro](../src/my_robot_description/urdf/arm.ros2_control.xacro) を読み込み、台車と並ぶ `Arm` システムを追加した。

| 関節 | 指令 `command_interface` | 状態 `state_interface` |
|---|---|---|
| `arm_joint1` | `position`（目標角度） | `position`（現在角度） |
| `arm_joint2` | `position`（目標角度） | `position`（現在角度） |

角度の単位はラジアン。関節名は [形状側の定義](../src/my_robot_description/urdf/arm.xacro) と完全に一致させる。アームは講義と同じく `mock_components/GenericSystem` と `calculate_dynamics=true` を使う。台車も既定ではモックで、起動引数 `use_real_hardware:=false` で明示できる。[Jazzyのモックの仕様](https://control.ros.org/jazzy/doc/ros2_control/hardware_interface/doc/mock_components_userdoc.html)

## 確認方法

ワークスペースのルートで実行する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select my_robot_description --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
model="$(ros2 pkg prefix --share my_robot_description)/urdf/my_robot.urdf.xacro"
xacro "$model" use_real_hardware:=false | sed -n '/<ros2_control /,/<\/ros2_control>/p'
```

WSL 2、Ubuntu 24.04、ROS 2 Jazzy でビルドに成功した。インストール先のXacroを展開すると、`MobileBase` と `Arm` はどちらもモックで、アームの両関節に位置の指令と状態が1つずつあることを確認できた。角度を送って動かす確認は、Step 2 でコントローラーを追加した後に行う。
