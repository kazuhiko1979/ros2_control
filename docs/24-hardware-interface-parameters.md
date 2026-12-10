# ハードウェア設定を Xacro から渡す

モーター ID やシリアルポートを C++ に固定すると、接続先を変えるたびにハードウェアパッケージを再ビルドすることになる。この実習では設定を `<ros2_control>` の `<hardware>` に置き、`on_init()` で読み取る。値の変更だけなら、設定を含むロボット記述パッケージを再ビルドすればよい。

## ハードウェアパラメーターと ROS パラメーター

ここで使う `<hardware><param>` は、ハードウェアプラグインに渡す設定値。ROS のノードパラメーター（`ros2 param` や YAML で管理する値）とは別の仕組み。Jazzy では `on_init()` の `HardwareComponentInterfaceParams` に含まれる `params.hardware_info.hardware_parameters` から、文字列のキーと値として取得する。[hardware component の公式ガイド](https://control.ros.org/jazzy/doc/ros2_control/hardware_interface/doc/hardware_interface_types_userdoc.html) · [on_init の公式ガイド](https://control.ros.org/jazzy/doc/ros2_control/hardware_interface/doc/writing_new_hardware_component.html)

実機プラグインには次の3項目を設定する。

```xml
<hardware>
  <plugin>my_robot_hardware/MobileBaseHardwareInterface</plugin>
  <param name="left_motor_id">10</param>
  <param name="right_motor_id">20</param>
  <param name="dynamixel_port">/dev/ttyACM0</param>
</hardware>
```

このワークスペースでは、実機モードのときだけ上の値が展開されるように [Xacro 設定](../src/my_robot_description/urdf/mobile_base.ros2_control.xacro) に置いた。モック側は `mock_components/GenericSystem` と `calculate_dynamics` の設定だけを使い、XL330 固有の値は必要としない。

## C++ で読み取る

`on_init()` で基底クラスを初期化した後、`params.hardware_info.hardware_parameters` から値を取り出す。このマップの値は文字列なので、モーター ID は整数へ変換してから保存する。実装では値の不足、整数以外、範囲外の ID、左右で同じ ID、空のポート名をエラーにする。

```cpp
const auto & hardware_parameters = params.hardware_info.hardware_parameters;
left_motor_id_ = std::stoi(hardware_parameters.at("left_motor_id"));
right_motor_id_ = std::stoi(hardware_parameters.at("right_motor_id"));
port_ = hardware_parameters.at("dynamixel_port");
```

実際の実装では、設定ミスを明確に知らせるため例外を捕まえてログを出し、`CallbackReturn::ERROR` を返す。値が正しい場合にだけドライバーを作る。設定の取得とシリアルポートのオープンは別の段階で、ポートを開くのは `on_configure()`。

## ビルドと設定値の確認

WSL 2 の Ubuntu 24.04、ROS 2 Jazzy で、ワークスペースのルートから実行する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-up-to my_robot_bringup --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash

urdf="$(ros2 pkg prefix --share my_robot_description)/urdf/my_robot.urdf.xacro"
xacro "$urdf" use_real_hardware:=true | grep -A5 '<hardware>'
xacro "$urdf" | grep -A4 '<hardware>'
```

実機モードの展開結果にはプラグイン名と3つの値が現れる。モックモードにはモックプラグインと `calculate_dynamics` が現れ、XL330 の値は含まれない。Xacro や URDF の設定ファイルを変更した場合は `my_robot_description` を含むパッケージを再ビルドする。C++ を変更した場合は `my_robot_hardware` も再ビルドする。

## 起動時の確認

モックの起動はハードウェアパラメーターを使わないことの確認になる。

```bash
ros2 launch my_robot_bringup my_robot.launch.xml use_rviz:=false
```

別の端末で `ros2 control list_hardware_components` を実行し、`mock_components/GenericSystem` が `active` ならモック設定は動作している。

実機プラグインでパラメーター値を C++ が読み取ることは、シリアルポートを開く前のログやエラーで確認する。実機ポートが利用できない環境では、`on_init()` が設定を受け取れた後に `on_configure()` がポートを開けず失敗することがある。その場合、プラグイン初期化成功とポート接続失敗を区別する。モーター ID とポートが正しく使われたかを最後まで確認するには、実機で起動し、通信とモーター応答を検証する必要がある。

## 検証結果

| 確認項目 | 結果 |
|---|---|
| C++ と Xacro の変更 | ID `10`、`20` とポート `/dev/ttyACM0` をソース設定に追加。ハードコード値を `HardwareInfo` から取得する実装に変更 |
| ビルド | `my_robot_description`、`my_robot_hardware`、`my_robot_bringup` の3パッケージが成功 |
| Xacro の実機展開 | 実機プラグインと ID `10` / `20`、ポート `/dev/ttyACM0` を確認 |
| Xacro のモック展開 | モックプラグインと `calculate_dynamics=true` を確認。XL330 用の値は含まれない |
| 実機通信 | 未確認。シリアルポートが接続できる環境が必要 |

現在の接続設定は講座用の値。別のモーターやポートを使うときは Xacro の値を実機の設定に合わせる。
