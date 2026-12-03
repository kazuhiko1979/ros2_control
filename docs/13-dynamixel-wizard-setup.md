# Arduino IDE で DYNAMIXEL の初期設定をする

セクション3の実機準備。講座と同じ [OpenRB-150 と XL330-M288-T](02-hardware.md) を使い、Arduino IDE からサーボ2台に ID **10** と **20** を設定する。LED と角度表示で、2台と個別に通信できることを確かめる。

OpenRB-150 上のスケッチがサーボと通信する。スケッチ内では、`Serial` が PC のシリアルモニター、`Serial1` がサーボ用。Arduino Uno などで試す場合は、ボードに合った DYNAMIXEL 用インターフェースが必要になる。 [Dynamixel2Arduino の対応ボード](https://github.com/ROBOTIS-GIT/Dynamixel2Arduino)

## Arduino IDE を準備する

1. PC の OS に合った Arduino IDE を入れる。「追加のボードマネージャーの URL」に `https://raw.githubusercontent.com/ROBOTIS-GIT/OpenRB-150/master/package_openrb_index.json` を追加する。 [Arduino IDE のダウンロード](https://www.arduino.cc/en/software)
2. ボードマネージャーで `Arduino SAMD` と `OpenRB` を入れ、ライブラリマネージャーで `Dynamixel2Arduino` を入れる。 [OpenRB-150 の Arduino IDE セットアップ](https://docs.robotis.com/docs/parts/controller/openrb-150/#development-environment)

## 実機をつなぐ

1. USB と外部電源を外した状態で、OpenRB-150 に XL330-M288-T を **1台だけ**接続する。サーボの給電には端子台 `Terminal VIN` を使う。XL330-M288-T の推奨電圧は **5 V**。マニュアルの図でジャンパーを **VIN 側**に合わせ、端子台の極性を確認する。以降、サーボケーブルやジャンパーを付け替える前にも USB と外部電源の両方を外す。 [ROBOTIS 日本の配線案内](https://e-shop.robotis.co.jp/product.php?id=488) · [XL330-M288-T の仕様](https://emanual.robotis.com/docs/en/dxl/x/xl330-m288/)
2. USB-C のデータケーブルで PC と基板をつなぎ、サーボに給電する。IDE でボードに `OpenRB-150`、ポートに接続した基板を選び、[初期設定スケッチ](examples/openrb150_first_setup/openrb150_first_setup.ino) を開いてアップロードする。
3. シリアルモニターを **115,200 bps** で開く。サーボ側は別の通信で、スケッチが **Protocol 2.0、57,600 bps** を使う。 [XL330-M288-T の工場出荷時設定](https://e-shop.robotis.co.jp/product.php?id=417)

## ID を設定して通信を確かめる

出荷時の ID は2台とも **1**。接続済みの台数はスキャンでは判別できないため、`a` や `b` を送る前にサーボが1台だけつながっていることを確認する。スケッチはトルクを無効にしてから ID を書き込む。 [XL330-M288-T の ID 仕様](https://emanual.robotis.com/docs/en/dxl/x/xl330-m288/#id7)

| 接続 | シリアルモニターから送る文字 | 成功時の表示と動作 |
|---|---|---|
| 1台目だけ | `s` → `a` → `s` | `Found ID 1` → `ID changed to 10` → `Found ID 10` |
| 2台目だけ | `s` → `b` → `s` | `Found ID 1` → `ID changed to 20` → `Found ID 20` |
| 2台を数珠つなぎ | `s` | `Found ID 10` と `Found ID 20` が表示される。角度が度単位で表示され、2台の LED が順番に短く点灯する |

各行で、表示を確認してから次の文字を送る。2台目につなぎ替えるときは、給電後にシリアルモニターを開き直せばよい。`s` を送って `Found ID` が出ない場合は、電源、ポート、配線、サーボの ID と通信速度を確認する。スケッチが検索するのは ID **1、10、20**。

## 確認結果

Ubuntu 24.04（x86_64）で OpenRB-150 ボードパッケージ 0.2.1 と Dynamixel2Arduino 0.8.2 を使い、ワークスペースのルートから実行した。

```bash
arduino-cli compile --fqbn OpenRB-150:samd:OpenRB-150 docs/examples/openrb150_first_setup
```

OpenRB-150 向けのビルドは成功した。この環境では `/dev/serial/by-id`、`/dev/ttyACM*`、`/dev/ttyUSB*` に実機が見つからず、アップロードと表の動作確認は未実施。

## 講座の PC 側 C++ ドライバー実習に進むとき

講座と同じように Ubuntu 上の C++ ドライバーからサーボを操作する段階では、Arduino IDE で OpenRB のサンプル `usb_to_dynamixel` をアップロードする。OpenRB-150 が PC の USB とサーボの通信を中継する状態に戻る。Wizard を使う場合にも、この中継スケッチが必要。 [USB 中継スケッチの書き戻し](https://docs.robotis.com/docs/parts/controller/openrb-150/#dynamixel-wizard-20)

## 参考

### Arduino で LED と角度を繰り返し確認する

1台の LED と角度を繰り返し確認する場合は、次のスケッチを使う。`motorId` を設定済みの `10` または `20` に合わせる。出荷時の1台で試す場合は `1` を使う。

```cpp
#include <Dynamixel2Arduino.h>

constexpr uint8_t motorId = 1;
constexpr uint32_t motorBaud = 57600;
Dynamixel2Arduino dxl(Serial1, -1);

void setup() {
  Serial.begin(115200);
  dxl.begin(motorBaud);
  dxl.setPortProtocolVersion(2.0);
}

void loop() {
  static bool turnLedOn = true;

  if (!dxl.ping(motorId)) {
    Serial.println("No reply: check ID, baud rate, power, and cable.");
  } else if (turnLedOn ? dxl.ledOn(motorId) : dxl.ledOff(motorId)) {
    turnLedOn = !turnLedOn;
    const float degrees = dxl.getPresentPosition(motorId, UNIT_DEGREE);
    if (dxl.getLastLibErrCode() == DXL_LIB_OK && dxl.getLastStatusPacketError() == 0) {
      Serial.print("Position (deg): ");
      Serial.println(degrees);
    } else {
      Serial.println("Position read failed.");
    }
  } else {
    Serial.println("LED write failed.");
  }

  delay(1000);
}
```

シリアルモニターを **115200 bps** で開く。サーボの LED が約1秒ごとに切り替わり、角度が表示されれば成功。スケッチからの書き込みは LED の切り替えだけで、トルクや目標位置は変更しない。 [位置を読み取る API](https://emanual.robotis.com/docs/en/popup/arduino_api/getPresentPosition/)

### 講座の DYNAMIXEL Wizard 2.0 で設定する手順

1. ROBOTIS の公式ページから DYNAMIXEL Wizard 2.0 を入れる。講座では設定に Windows を使い、ドライバーの開発は Ubuntu で行う。 [Wizard のインストール](https://emanual.robotis.com/docs/en/software/dynamixel/dynamixel_wizard2/#software-installation)
2. [実機をつなぐ](#実機をつなぐ) の配線手順に従い、OpenRB-150 にサーボを **1台だけ**接続する。
3. Wizard のスキャン設定で **Protocol 2.0**、OpenRB-150 が表示されたシリアルポート、**57,600 bps** を選ぶ。ID の検索範囲には **1、10、20** を含める。Windows の `COM5` は講座の例。初期状態の1台をスキャンし、`XL330-M288-T` が **ID 1** で検出されることを確認する。 [工場出荷時の設定](https://e-shop.robotis.co.jp/product.php?id=417) · [Wizard のスキャン方法](https://docs.robotis.com/docs/software/dynamixel_wizard_2_0/basic_features/)

#### Wizard で ID を設定する

1. 1台目の `Torque Enable` が `0` であることを確認し、`ID` を **1 → 10** に変更して保存する。
2. 同じ手順で2台目を単独で接続し、`ID` を **1 → 20** に変更する。両方とも初期値は1なので、個別に設定すると同じ ID への書き込みを避けられる。
3. 電源を切ってから1台目と2台目を数珠つなぎにし、電源を入れて再スキャンする。**10 と 20 が1台ずつ**見つかれば成功。各 ID を選んで `LED` を `1 → 0` と切り替え、選んだサーボだけが点灯・消灯することを確かめる。 [XL330-M288-T の制御テーブル](https://emanual.robotis.com/docs/en/dxl/x/xl330-m288/#control-table)

### 速度と位置を試す

サーボを固定し、軸に干渉する物をよけてから、1台ずつ試す。`Operating Mode` を変更するときは先に `Torque Enable=0` にする。速度モードでは目標速度をゼロにしてからトルクを有効にし、小さな速度を指令する。確認後は目標速度をゼロに戻し、停止してからトルクを無効にする。位置モードでは、現在の角度に近い目標から試す。トルクを有効にした軸を手で動かさない。 [動作モードとトルク設定](https://emanual.robotis.com/docs/en/dxl/x/xl330-m288/#operating-mode11)

| 設定・計測項目 | アドレス | 意味 |
|---|---:|---|
| `ID` | 7 | 同じバス上でサーボを識別する番号 |
| `Operating Mode` | 11 | `1` は速度制御、`3` は位置制御。工場出荷時は `3` |
| `Torque Enable` / `LED` | 64 / 65 | それぞれ `0` で無効・消灯、`1` で有効・点灯 |
| `Goal Velocity` / `Goal Position` | 104 / 116 | 指令する速度・位置 |
| `Present Velocity` / `Present Position` | 128 / 132 | サーボから読み取る速度・位置 |
| `Present Input Voltage` / `Present Temperature` | 144 / 146 | 現在の電圧・温度 |

例えば **ID 10 の LED を点灯**する操作は、「ID 10 のサーボのアドレス 65 に値 1 を書く」と表せる。後続の C++ ドライバーでは、このような読み書きをコードにする。 [XL330-M288-T の制御テーブル](https://emanual.robotis.com/docs/en/dxl/x/xl330-m288/#control-table)
