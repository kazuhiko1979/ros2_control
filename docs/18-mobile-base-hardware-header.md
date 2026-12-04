# 移動台車のハードウェアインターフェースを宣言する

[前の実習](17-my-robot-hardware-package.md)で作ったパッケージに、[mobile_base_hardware_interface.hpp](../src/my_robot_hardware/include/my_robot_hardware/mobile_base_hardware_interface.hpp) を追加した。左右2輪を一つの単位として扱うため、`MobileBaseHardwareInterface` は `hardware_interface::SystemInterface` を継承する。ハードウェアコンポーネントはライフサイクルを持ち、controller manager が状態を管理する。 [ROS 2 Control のハードウェア実装ガイド](https://control.ros.org/jazzy/doc/ros2_control/hardware_interface/doc/writing_new_hardware_component.html)

## 6つのメソッド

| メソッド | 実装する処理 |
|---|---|
| `on_init` | URDF から渡される設定を読み、ポート名や左右のモーター ID などを準備する |
| `on_configure` | ドライバーで通信ポートを開く |
| `on_activate` | モーターを速度制御に設定し、トルクを有効にする |
| `on_deactivate` | トルクを解除する |
| `read` | モーターの位置と速度を読み、状態インターフェースに反映する |
| `write` | 指令インターフェースの目標速度をモーターに送る |

講座では `on_init` が `HardwareInfo` を直接受け取る。この環境の Jazzy (`hardware_interface` 4.48.1) ではその形式が非推奨なので、`HardwareComponentInterfaceParams` を受け取る。URDF 由来の情報は `params.hardware_info` に入っている。 [ros2_control の移行ガイド](https://github.com/ros-controls/ros2_control/blob/master/doc/migration.rst)

## 制御ループ

controller manager は、ハードウェアの `read()` → コントローラーの `update()` → ハードウェアの `write()` の順で処理する。この移動台車の設定は `update_rate: 50` なので、目標は1秒に50回、1周期あたり20 ms。 `read` と `write` に渡される `period` は前回の制御ループからの経過時間。 [コントローラー設定](../src/my_robot_bringup/config/my_robot_controllers.yaml) · [Controller Manager の更新周期](https://control.ros.org/jazzy/doc/ros2_control/controller_manager/doc/userdoc.html#parameters)

## 確認結果

WSL の Ubuntu 24.04、ROS 2 Jazzy、GCC 13.3 で、ワークスペースのルートから実行した。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select my_robot_hardware --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
```

依存関係を解決してパッケージをビルドできることを期待し、実際に `1 package finished` となった。宣言だけの段階なので、ヘッダーを読み込む一時的な C++ ファイルも `cmake --build` でオブジェクトまでコンパイルし、6つの `override` が基底クラスの宣言と一致することを確認した。本体の実装とプラグイン登録は後の実習で行う。
