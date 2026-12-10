# 移動台車を起動して検証する

同じ起動ファイルで、モーターなしの **モック**と **XL330 実機**を切り替えられる。まずモックで起動と停止指令を確認し、実機を接続したら同じ手順でハードウェアの状態を確認する。

| 起動引数 | 読み込むプラグイン | 何を確認できるか |
|---|---|---|
| 省略または `use_real_hardware:=false` | `mock_components/GenericSystem` | モーターなしで、起動、コントローラー、キー入力を確かめられる |
| `use_real_hardware:=true` | `my_robot_hardware/MobileBaseHardwareInterface` | シリアルポート経由で実機の XL330 と通信する |

## 起動から車輪を制御するまで

**起動時**は、起動引数を受け取った Xacro が、選択したプラグイン名を URDF の `<ros2_control>` に入れる。`robot_state_publisher` がこのモデルを `/robot_description` に配信すると、controller manager が機器名 `MobileBase` を読み込み、設定・有効化を行う。実機の場合は `on_init()` で設定を準備し、`on_configure()` でポートを開き、`on_activate()` でモーターを速度モードにする。 [Xacro 設定](../src/my_robot_description/urdf/mobile_base.ros2_control.xacro) · [プラグイン定義 XML](../src/my_robot_hardware/my_robot_hardware_interface.xml) · [Jazzy の Controller Manager ガイド](https://control.ros.org/jazzy/doc/ros2_control/controller_manager/doc/userdoc.html)

**運転時**は、テレオペが「台車をどの速さで動かすか」を送り、`diff_drive_controller` が左右の車輪の目標速度に変換する。実機モードの流れは次のとおり。

```text
指令  キーボード → /diff_drive_controller/cmd_vel → diff_drive_controller
                                                    ↓ 左右輪の目標速度
      XL330 ← OpenRB-150 ← XL330 ドライバー ← ハードウェアインターフェース

状態  XL330 → ドライバー → ハードウェアインターフェース → 車輪の位置・速度
```

controller manager の制御周期は **50 Hz**。毎周期、車輪の状態を読む `read()`、コントローラーが指令を計算する `update()`、車輪へ指令を送る `write()` の順で処理する。`joint_state_broadcaster` は車輪の状態を `/joint_states` に配信し、`robot_state_publisher` はその値を使って TF を更新する。 [制御ループの実装](19-mobile-base-hardware-implementation.md) · [コントローラー設定](../src/my_robot_bringup/config/my_robot_controllers.yaml)

## 検証手順

### 1. ビルドして、読み込むプラグイン名を確認する

ワークスペースのルートで実行する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash

urdf="$(ros2 pkg prefix --share my_robot_description)/urdf/my_robot.urdf.xacro"
xacro "$urdf" | grep '<plugin>'
xacro "$urdf" use_real_hardware:=true | grep '<plugin>'
```

1行目のプラグインは `mock_components/GenericSystem`、2行目は `my_robot_hardware/MobileBaseHardwareInterface`。ここで確認できるのは、展開した URDF が読み込み先を正しく指定していること。

### 2. 端末Aでモックを起動する

```bash
ros2 launch my_robot_bringup my_robot.launch.xml use_rviz:=false
```

起動したままにする。Python 版を使うときは `my_robot.launch.py` に置き換える。RViz を使う場合は `use_rviz:=false` を外し、Fixed Frame を `odom` にする。

### 3. 端末Bで状態を調べ、キーボードを起動する

別端末でもワークスペースのルートから実行する。

```bash
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 control list_hardware_components
ros2 control list_controllers

ros2 run teleop_twist_keyboard teleop_twist_keyboard --ros-args \
  -r cmd_vel:=/diff_drive_controller/cmd_vel -p stamped:=true
```

`MobileBase`、`joint_state_broadcaster`、`diff_drive_controller` がすべて `active` なら次へ進む。速度指令の宛先は `-r` で合わせ、`stamped:=true` で時刻付きのメッセージを送る。

### 4. 端末Cで停止指令が届くことを確認する

```bash
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 topic echo /diff_drive_controller/cmd_vel geometry_msgs/msg/TwistStamped --once
```

受信待ちになったら端末Bに戻り、`k` を押す。端末Cに時刻と `linear.x: 0.0`、`angular.z: 0.0` に相当する値が表示されれば、宛先とメッセージ型を確認できた。検証を終えたら端末B、A の順に `Ctrl+C` で終了する。 [キーボード操作の詳細](11-mobile-base-launch.md)

### 5. 実機モードに切り替える

モックを終了してから、[OpenRB-150 と XL330 の初期設定](13-dynamixel-wizard-setup.md)に沿って中継用スケッチとモーター ID を確認する。この実装の接続先は `/dev/ttyACM0`、左 ID は `10`、右 ID は `20`。初めて動かすときは、車輪が床や周囲に当たらない状態で試す。

```bash
ros2 launch my_robot_bringup my_robot.launch.xml use_real_hardware:=true use_rviz:=false
```

起動ログでプラグインの読み込み → 初期化 → ポート設定 → 有効化の順に確認する。有効化できたら手順3と4を繰り返す。ポートを開けない場合は、WSL が OpenRB-150 を認識しているか、検出されたポート名が設定と一致するかを確認する。

## 検証結果

確認環境は WSL 2 の Ubuntu 24.04、ROS 2 Jazzy。実機のシリアルポートは検出されなかった。

| 確認項目 | 実際の結果 |
|---|---|
| ビルド | 全4パッケージ成功 |
| Xacro の展開 | モック・実機の両方で指定したプラグインが1つずつ出力された。左右の関節の状態・指令インターフェースは両モードで一致した |
| モックの起動 | XML・Python の両版でコントローラー2個が有効になった。XML 版の状態一覧では `MobileBase` とコントローラー2個がすべて `active` |
| テレオペの停止指令 | XML 版のモックで `k` を送ると、`/diff_drive_controller/cmd_vel` で速度ゼロの `TwistStamped` を受信した |
| 実機未接続での起動 | XML・Python の両版で実機用プラグインを読み込み、`Successful initialization of hardware 'MobileBase'` が出た。その後 `Could not initialize the XL330 port /dev/ttyACM0` が出て、有効化には進まなかった |

実機接続時の有効化と車輪の回転、RViz 表示は今回未確認。
