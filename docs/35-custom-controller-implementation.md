# 自作コントローラーの計算を実装する

[ヘッダーを作った実習](34-custom-controller-header.md)に続き、[my_controller.cpp](../src/my_robot_controllers/src/my_controller.cpp) に、関節の設定と次の指令を計算する処理を追加した。

| メソッド | 担当すること |
|---|---|
| `on_init()` | `joints`、`interface_name`（既定値 `position`）、`coefficient`（既定値 `0.8`）を宣言する |
| `on_configure()` | パラメーターを読み、`~/joints_command` を購読する |
| `command_interface_configuration()`、`state_interface_configuration()` | `arm_joint1/position` のような書き込み先と読み取り元を指定する |
| `on_activate()` | 現在値を最初の目標にし、前回の指令を破棄する |
| `update()` | 現在値と目標値から次の指令を計算し、各関節の指令インターフェースへ書く |

指令は `example_interfaces/msg/Float64MultiArray` の `data` に、設定した関節と同じ順序で入れる。個数が違う指令や非有限値を含む指令は受け付けない。購読した値は `RealtimeBuffer` を経由して制御ループに渡る。

```text
次の指令 = 係数 × 目標値 + (1 − 係数) × 現在値
```

たとえば係数が `0.8`、現在値が `0.0 rad`、目標値が `1.0 rad` なら、最初の指令は `0.8 rad`。次の計算には、その時点で読み取った実際の関節の値を使う。係数は更新1回ごとに適用するため、同じ係数でも制御周期が変わると、目標への近づき方が変わる。

## ビルド

WSL 2、Ubuntu 24.04、ROS 2 Jazzy で、ワークスペースのルートから実行する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select my_robot_controllers --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
```

ビルドに成功し、`install/my_robot_controllers/lib/libmy_robot_controllers.so` が生成された。プラグイン登録と Controller Manager からの起動、モックでの角度変化の確認は以降の実習で行う。
