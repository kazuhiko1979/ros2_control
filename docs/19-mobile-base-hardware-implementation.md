# 移動台車のハードウェアインターフェースを実装する

[前の実習](18-mobile-base-hardware-header.md)で宣言した6つのメソッドを、[mobile_base_hardware_interface.cpp](../src/my_robot_hardware/src/mobile_base_hardware_interface.cpp) に実装した。左右のモーターとの通信は XL330 ドライバーが担当し、ハードウェアインターフェースは ROS 2 の指令と車輪の状態を受け渡す。

## 準備と停止

| メソッド | 実装した処理 |
|---|---|
| `on_init()` | Jazzy の基底クラスに URDF の情報を渡し、左 ID `10`、右 ID `20`、ポート `/dev/ttyACM0` でドライバーを作る |
| `on_configure()` | `driver_->init()` でシリアルポートを開く |
| `on_activate()` | 左右の位置・速度の状態と速度指令をゼロにし、両モーターを速度モードにする |
| `on_deactivate()` | 左右両方のトルク解除を試み、解除を確認できなければエラーを返す |

ポートと ID は、この段階では講座に合わせた固定値。片側の有効化に失敗した場合や運転中の読み書きに失敗した場合も、両方のトルク解除を試みる。

## 読み取りと指令

`read()` はドライバーから左右の**角速度**を読み、`set_state()` で共有する。角度は、実際の角速度と前回からの経過時間を使って推定する。

```cpp
const double left_angle = get_state(left_position) + left_speed * dt;
```

例えば車輪が `2 rad/s` で回り、周期が `0.02 s` なら、その周期に回った角度は約 `0.04 rad`。この値を前回の角度に足す。車輪が何回も回った分も積み上がる。推定なので測定誤差は蓄積する。

`write()` はコントローラーが計算した目標角速度を `get_command()` で取り出し、XL330 に送る。左右の値を確認してから送信し、有限でない値や XL330 の設定可能な速度上限を超えた値は拒否する。関節名とインターフェース名は、URDF で宣言した `base_left_wheel_joint/velocity` などと一致させる。 [Jazzy のハードウェア実装ガイド](https://control.ros.org/jazzy/doc/ros2_control/hardware_interface/doc/writing_new_hardware_component.html) · [XL330 の速度上限](https://emanual.robotis.com/docs/en/dxl/x/xl330-m288/#velocity-limit44)

## ビルドと確認結果

WSL 2 の Ubuntu 24.04.5、ROS 2 Jazzy、`hardware_interface` 4.48.1 で、ワークスペースのルートから実行した。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select my_robot_hardware --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
test -f install/my_robot_hardware/lib/libmy_robot_hardware.so
```

ビルドは `1 package finished`。期待どおり共有ライブラリが生成された。別の一時プログラムからこのライブラリを呼び、ワークスペースの URDF と疑似シリアルで、初期化、速度・角度の更新、左右の指令値、トルク解除を確認した。ポートを開けない場合、右モーターの有効化に失敗した場合、速度指令が範囲外の場合もエラーを確認した。

実機は未確認。controller manager からこのクラスを読み込むためのプラグイン登録は次の実習で行う。
