# XL330 の速度制御と位置制御を試す

[前の実習](15-xl330-driver-ros2-node.md)で作った `test_motors` から、[C++ ドライバー](../src/dxl_test/include/dxl_test/xl330_driver.hpp)の関数を呼び出す。速度モードは「どの速さで回すか」、位置モードは「どの角度に合わせるか」を指定する。実行するモードはコマンドで切り替えられる。

## 実機を準備する

1. [Arduino IDE の初期設定](13-dynamixel-wizard-setup.md)で、サーボ2台の ID を **10 と 20** に設定する。OpenRB-150 には `usb_to_dynamixel` を書き込み、PC とサーボの通信を中継させる。
2. サーボ本体を固定し、軸やホーンが周囲に当たらないことを確認する。位置テストでは起動時の角度から目標角度まで回転する。
3. OpenRB-150 を WSL 側から使える状態にする。次のコマンドを接続前後で比べ、増えたポートを使う。同じポートを開いている Arduino IDE のシリアルモニターや Wizard は閉じる。

```bash
ls /dev/serial/by-id/ 2>/dev/null
find /dev -maxdepth 1 \( -name 'ttyACM*' -o -name 'ttyUSB*' \)
```

## ビルドして動かす

ワークスペースのルートで実行する。`/dev/ttyACM0` は例なので、確認したデバイス名に置き換える。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select dxl_test --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash

ros2 run dxl_test test_motors /dev/ttyACM0 velocity
ros2 run dxl_test test_motors /dev/ttyACM0 position
```

| モード | 指令 | 期待する観察 |
|---|---|---|
| `velocity` | ID 10 に `+π rad/s`、ID 20 に `−π rad/s` | 逆方向に毎秒約半回転する。5秒後の読み取りはそれぞれ約 `+3.14`、`−3.14 rad/s` |
| `position` | 両方に `π/2 rad` | ドライバーのゼロ位置を基準に、両方が約90°の位置に移動する。3秒後の読み取りは約 `1.57 rad` |

1回転は `2π rad`。そのため `π rad/s` は毎秒半回転で、5秒ならおよそ2.5回転。角度の `π/2 rad` は90°。位置の指令では、現在の角度にかかわらず、基準位置から90°の場所に合わせる。

## 停止とエラー時の処理

速度テストは測定後に目標速度をゼロにする。両モードとも、終了時や Ctrl+C による中断時には ID 10 と 20 のトルク解除を試みる。トルク解除後は位置を保持しなくなる。通信が切れてトルク解除を確認できない場合はエラーが表示される。必要ならサーボ電源を切って停止する。

動作モードの変更はトルクを無効にしてから行う。ドライバーは通信結果を調べ、書き込みに失敗した場合は次の操作に進まない。これにより、モード設定の失敗や読み取り失敗をプログラムで判別できる。 [XL330-M288-T の動作モードと制御テーブル](https://emanual.robotis.com/docs/en/dxl/x/xl330-m288/#operating-mode11)

## 今回の確認結果

WSL の Ubuntu 24.04.5、ROS 2 Jazzy、Dynamixel SDK 4.0.3 で `dxl_test` のビルドに成功した。引数がなければ使い方を表示して終了コード `2`、存在しないポートを指定すると終了コード `1` になることを確認した。

一時的な疑似シリアルポートで ID 10 と 20 の応答を再現し、両モードの指令値、読み戻し、終了時のトルク解除を確認した。ID 20 のモード設定を拒否した場合も、その ID を有効化せず両方のトルクを解除する指令を送った。実機のポートは WSL 上で確認できず、実際の回転方向、角度、速度の測定は未実施。
