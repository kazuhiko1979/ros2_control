# 自作コントローラーのパッケージとヘッダーを作る

アームの目標角度と現在角度から、次の角度指令を計算する `MyController` を作る。今回は `ament_cmake` の `my_robot_controllers` パッケージを追加し、[my_controller.hpp](../src/my_robot_controllers/include/my_robot_controllers/my_controller.hpp) にクラスの宣言を置いた。

## ヘッダーの役割

| 宣言 | 実装時に担当すること |
|---|---|
| `command_interface_configuration()` | 書き込むインターフェースを指定する。例は `arm_joint1/position` |
| `state_interface_configuration()` | 現在値を読むインターフェースを指定する |
| `on_init()`、`on_configure()`、`on_activate()` | パラメーター、購読、起動時の状態を準備する |
| `update(time, period)` | 各関節の現在値と目標値から次の指令を計算する |

クラスは `controller_interface::ControllerInterface` を継承する。ROS 2 Controlの制御ループでは、ハードウェアの `read()` の後にコントローラーの `update()` が実行され、その指令をハードウェアの `write()` が受け取る。[Jazzyのコントローラー作成ガイド](https://control.ros.org/jazzy/doc/ros2_controllers/doc/writing_new_controller.html)

関節名、インターフェース名、係数をメンバーに持つ。係数が `0.5` なら、今の角度から目標までの差の半分を進む指令を計算する予定。講義に合わせて購読には `example_interfaces/msg/Float64MultiArray` を使う。従来のアーム用コントローラーが使う `std_msgs/msg/Float64MultiArray` とはメッセージ型が異なる。購読処理と制御ループの間で目標値を受け渡すために `RealtimeBuffer` を用意した。

## ビルド確認

WSL 2、Ubuntu 24.04、ROS 2 Jazzy で、ワークスペースのルートから実行する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select my_robot_controllers --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
```

パッケージのビルドに成功した。インストール先のヘッダーを別のCMakeプロジェクトから読み込み、コンパイルしてJazzyの基底クラスと宣言が一致することも確認した。C++のメソッド本体とプラグイン登録は以降の実習で追加する。
