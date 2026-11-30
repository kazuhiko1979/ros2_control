# 実習で使うハードウェア

前のノートは [01. ros2_control 入門](01-introduction.md)。

## 実機あり・なしで進める方法

講座では ROBOTIS の OpenRB-150 と DYNAMIXEL サーボを使う。実機が手元になくても、モックハードウェアで指令と状態の流れを確認したり、Gazebo でロボットモデルの動きを確認したりできる。講座のコードは、関節数、モーターやセンサーの型式、通信方式に合わせて自分の機器へ移植する際のひな形になる。 [モックハードウェアの例](https://control.ros.org/jazzy/doc/ros2_control_demos/example_2/doc/userdoc.html) · [Gazebo 連携](https://control.ros.org/jazzy/doc/gz_ros2_control/doc/index.html)

## 講座の実機構成

講義でいう **OpenRB-150 Starter Kit** は、日本の ROBOTIS 公式店では **OpenRB-150 Tutorial Kit**（品番 `902-0184-000`）として販売されている。公式店の掲載価格は税込 **8,602円**。DYNAMIXEL はサーボの製品シリーズ名。 [ROBOTIS 日本の製品ページ](https://e-shop.robotis.co.jp/product.php?id=488)

| 機材 | 内容 |
|---|---|
| OpenRB-150 | キットに 1 枚。USB Type-C、DYNAMIXEL 用の TTL 3 ピンポート4基、外部給電用端子台を備える |
| DYNAMIXEL XL330-M288-T | キットに 1 台。講座と同じ 2 台構成にする場合は、同型を 1 台追加する |
| X3P ケーブル | キットに 1 本。基板とサーボ、またはサーボ同士をつなぐ 3 ピンケーブル。2 台目との接続にはもう 1 本使う |
| 取付ねじ | M2×6 が6本、M2×8 が10本。メーカーの同梱品一覧に記載 |
| USB データケーブル | 別途用意する。基板側は USB Type-C、PC 側はポートに合わせる |
| サーボ用外部電源 | 別途用意する。OpenRB-150 の電源端子台に接続する |

通信は `PC ↔ USB ↔ OpenRB-150 ↔ TTL バス ↔ サーボ` の順。XL330-M288-T は位置・速度・電流制御などに対応し、内蔵エンコーダーで測った位置を読み出せる。ROBOTIS のマニュアルによると、OpenRB-150 の出荷時ファームウェアは `usb_to_dynamixel` で、DYNAMIXEL Wizard 2.0 で設定や動作確認ができる。 [キットの同梱品](https://www.robotis.com/shop/item_export_only.php?it_id=902-0184-000) · [サーボの仕様](https://emanual.robotis.com/docs/en/dxl/x/xl330-m288/) · [OpenRB-150 のマニュアル](https://docs.robotis.com/docs/parts/controller/openrb-150/)

2 台構成ではサーボ同士を数珠つなぎにできる。同型サーボの初期 ID はどちらも `1` なので、1 台ずつ接続して別々の ID を設定する。追加サーボ（品番 `902-0163-000`）の公式店掲載価格は税込 **4,070円**で、X3P ケーブル1本が同梱される。キットと追加サーボの掲載価格の合計は **12,672円**で、外部電源・USB ケーブル・送料は別。 [追加サーボの製品ページ](https://e-shop.robotis.co.jp/product.php?id=417)

## USB 給電についての確認

講義では PC の USB だけで給電できると説明している。XL330-M288-T の推奨電圧は 5 V だが、5 V 時の拘束電流は **1 台あたり 1.47 A**。OpenRB-150 のマニュアルでは USB 側を内蔵ヒューズで **500 mA** に制限すると記載しており、日本の ROBOTIS 製品ページはサーボ駆動時に端子台から外部給電するよう案内している。実機実習では **PC の USB をデータ通信用に使い、サーボは端子台から外部給電する**。電源電圧はボードとサーボ双方の仕様に合わせる。 [サーボの電気仕様](https://emanual.robotis.com/docs/en/dxl/x/xl330-m288/) · [OpenRB-150 の給電仕様](https://docs.robotis.com/docs/parts/controller/openrb-150/) · [ROBOTIS 日本の給電案内](https://e-shop.robotis.co.jp/product.php?id=488)

今回は公式資料で構成と仕様を確認した。実機やシミュレーターを用いた動作確認は未実施。講座の次の内容は `ros2_control` のインストール。
