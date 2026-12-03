# XL330 の C++ ドライバーを読む

セクション3の教材 [xl330_driver.hpp](../src/dxl_test/include/dxl_test/xl330_driver.hpp) は、Ubuntu 側から XL330-M288-T を操作する C++ ドライバー。呼び出し側はサーボの ID と、角度なら rad、角速度なら rad/s を渡す。レジスターのアドレスや数値の変換はドライバーの中で扱う。

[前の実習](13-dynamixel-wizard-setup.md)では Arduino IDE で OpenRB-150 に初期設定スケッチを書き込み、サーボの ID を 10 と 20 に設定する。このドライバーに進むときは、同じ Arduino IDE で OpenRB-150 に `usb_to_dynamixel` を書き込み、PC とサーボの通信を中継させる。

```text
Ubuntu の C++ プログラム → USB → OpenRB-150 → DYNAMIXEL バス → XL330
```

## コードを読む順番

| 段階 | メソッド | 何をするか |
|---|---|---|
| 準備 | `XL330Driver(device_name)` | シリアルポートを扱う `PortHandler` と Protocol 2.0 のパケットを扱う `PacketHandler` を用意する |
| 接続 | `init()` | ポートを開き、57,600 bps を設定する。両方成功すると `0`、失敗すると `-1` を返す |
| 有効化 | `activateWithPositionMode(id)` / `activateWithVelocityMode(id)` | 対象 ID の動作モードを設定し、トルクを有効にする |
| 指令 | `setTargetPositionRadian(id, angle)` / `setTargetVelocityRadianPerSec(id, speed)` | 目標角度や角速度をサーボ用の整数に変換して書く |
| 計測 | `getPositionRadian(id)` / `getVelocityRadianPerSec(id)` | サーボから読み取った整数を rad または rad/s に戻す |
| 無効化 | `deactivate(id)` | 対象 ID のトルクを無効にする |

`device_name` は WSL で認識されたシリアルデバイスのパス。例えば `/dev/ttyACM0`。ポートを開く処理は SDK の C++ サンプルと同じ考え方で、後続の ROS 2 ノードやハードウェアインターフェースからも同じクラスを呼び出せる。 [ROBOTIS の Protocol 2.0 C++ サンプル](https://github.com/ROBOTIS-GIT/DynamixelSDK/blob/master/c%2B%2B/example/protocol2.0/read_write/read_write.cpp)

## 制御テーブルと単位

制御テーブルはサーボ内部の設定・計測項目の一覧。コードのアドレスと SDK 関数のバイト数を照合すると、どの項目を操作しているか分かる。 [XL330-M288-T の制御テーブル](https://emanual.robotis.com/docs/en/dxl/x/xl330-m288/#control-table)

| 項目 | アドレス | サイズ | コードでの扱い |
|---|---:|---:|---|
| `Operating Mode` | 11 | 1 バイト | 速度制御は `1`、位置制御は `3` |
| `Torque Enable` | 64 | 1 バイト | `1` で有効、`0` で無効 |
| `Goal Velocity` / `Present Velocity` | 104 / 128 | 各 4 バイト | 生値 1 は 0.229 rpm |
| `Goal Position` / `Present Position` | 116 / 132 | 各 4 バイト | 生値 1 は約 0.088° |

- **位置**は rad を度に直してから 0.088 で割り、コード内の基準値 2048 を足す。読み取りは逆順。例えば、このドライバーの `0 rad` はサーボの生値 `2048` に対応する。位置モード `3` の工場出荷時の目標範囲は生値 `0〜4095`。講座で触れた多回転位置制御は別のモード。
- **速度**は rad/s に `60 / (2π)` を掛けて rpm に直し、0.229 で割る。例えば `1 rad/s` は約 9.55 rpm で、コードが送る整数は `41`。

## 教材コードの動作を確認するとき

`init() == 0` が示すのは、ポートを開いて通信速度を設定できたことまで。[実機テストの章](16-xl330-driver-test.md)でドライバーに通信結果の確認を追加した。現在は、モード変更の前にトルクを無効にし、サーボとの読み書きに失敗した場合は例外で呼び出し側へ知らせる。 [ROBOTIS の EEPROM 書き込み条件](https://emanual.robotis.com/docs/en/dxl/x/xl330-m288/#area-eeprom-ram)

## 今回の確認結果

WSL の Ubuntu 24.04.5、GCC 13.3、ROS 2 Jazzy 環境に入っている Dynamixel SDK を使用。ワークスペースのルートで、ヘッダーの構文を次のコマンドで確認した。

```bash
printf '#include <dxl_test/xl330_driver.hpp>\n' |
  g++ -std=c++17 -fsyntax-only -x c++ \
    -I src/dxl_test/include -I /opt/ros/jazzy/include -
```

エラーなし。全メソッドを参照する一時プログラムも、SDK の `libdynamixel_sdk.so` とリンクできた。一時プログラムの実行と実機での通信・回転は未確認。
