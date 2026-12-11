# Step 2　アームの位置コントローラーを設定する

[Step 1](27-arm-project-step-1.md) で宣言した2関節の位置インターフェースに、目標角度を渡すコントローラーを設定した。設定先は既存の [my_robot_controllers.yaml](../src/my_robot_bringup/config/my_robot_controllers.yaml)。

| 設定 | 値 | 役割 |
|---|---|---|
| コントローラー名 | `arm_joints_controller` | 次のステップでコントローラーを起動するときに使う名前 |
| `type` | `forward_command_controller/ForwardCommandController` | Controller Manager が読み込むプラグイン |
| `joints` | `["arm_joint1", "arm_joint2"]` | 指令の1番目と2番目が対応する関節 |
| `interface_name` | `position` | 指令を渡すインターフェース |

起動後は `/arm_joints_controller/commands` に `std_msgs/msg/Float64MultiArray` で目標角度を送る。たとえば `[0.5, 1.0]` なら、関節1に `0.5 rad`、関節2に `1.0 rad` が渡る。コントローラーは入力値を各関節へ渡す。途中の軌道を補間する機能は、軌道用のコントローラーが担当する。[JazzyのForward Command Controller仕様](https://control.ros.org/jazzy/doc/ros2_controllers/forward_command_controller/doc/userdoc.html)

台車の `diff_drive_controller` は引き続き車輪の速度指令を担当する。`joint_state_broadcaster` は、台車とアームから取得できる関節状態を `/joint_states` に配信する。

## 確認結果

WSL 2、Ubuntu 24.04、ROS 2 Jazzy でワークスペースのルートから実行した。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select my_robot_bringup --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
```

ビルドは成功した。インストール先のYAMLとXacro展開結果を照合し、関節名と順番、位置インターフェースが一致することを確認した。Jazzy環境に登録済みのプラグイン名も確認した。コントローラーの起動とモックへの角度指令は Step 3 で確認する。
