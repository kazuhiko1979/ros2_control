# 秋月電子でそろえる実習機材とシミュレーション

講座の機材構成は [02. 実習で使うハードウェア](02-hardware.md) を参照。ここでの価格は秋月電子の通販表示をもとにした税込の目安。送料は別。

## サーボ1台で指令とフィードバックを試す

講座と同じように、PC からサーボに位置を指令し、実際の位置や速度を読み取る実習ができる構成。

| 秋月電子の商品 | 販売コード | 価格の目安 |
|---|---:|---:|
| [FEETECH STS3215 12 V（STS3215-C018）](https://akizukidenshi.com/catalog/g/g130969/) | 130969 | 3,580円 |
| [Waveshare シリアルバスサーボドライバーボード 25514](https://akizukidenshi.com/catalog/g/g131227/) | 131227 | 1,280円 |
| [ACアダプター 12 V・4 A AD-A120P400](https://akizukidenshi.com/catalog/g/g129379) | 129379 | 2,100円 |

上の3点で **6,960円**。PC とボードをつなぐ USB Type-C データケーブル、ボードとサーボをつなぐ対応3ピンケーブルも用意する。PC の USB は通信用で、サーボはボードの DC ジャックから外部給電する。この電源の組み合わせは表の **12 V 版**向け。2台に増やす場合はサーボごとに異なる ID を設定し、電源とボードの許容電流を台数・負荷に合わせて確認する。 [ボードの仕様](https://docs.waveshare.com/Bus_Servo_Adapter_A) · [サーボの仕様](https://akizukidenshi.com/catalog/g/g130969/)

講座の DYNAMIXEL 用通信部分は FEETECH 用に置き換える。関節名や位置・速度インターフェースを揃えれば、上位コントローラーの構成を流用できる。 [ros2_control の構成](https://control.ros.org/jazzy/doc/getting_started/getting_started.html)

## 実機と同じアームモデルを Gazebo で試す

秋月電子の **SO-101 ACアダプター付（131169）** は **46,280円**。操作するリーダーアームと、その動きに追従するフォロワーアームを組むためのキット。フレームは別途3Dプリントするか、秋月電子の **3Dプリントパーツ（131222、7,280円）** を追加する。両方を購入する場合は **53,560円**。 [ACアダプター付きキット](https://akizukidenshi.com/catalog/g/g131169/) · [3Dプリントパーツ](https://akizukidenshi.com/catalog/g/g131222/)

公開されているコミュニティ実装には、SO-101 の URDF、ROS 2 Jazzy と Gazebo Harmonic でのシミュレーション、MoveIt 2、実機フォロワー用のハードウェアインターフェースが含まれる。実機を買う前に同じ機種のモデルで試せる。 [SO-101 の ROS 2 プロジェクト](https://github.com/adoodevv/so101_ros2)

## 購入せずに制御の基本を試す

ros2_control 公式デモの **RRBot** で、2関節アームへの位置指令と状態確認を練習できる。まず制御の流れを試すなら RRBot、購入候補と同じアームをシミュレーションするなら SO-101 の Gazebo モデルが適している。 [RRBot 公式デモ](https://control.ros.org/jazzy/doc/ros2_control_demos/example_1/doc/userdoc.html) · [SO-101 の Gazebo モデル](https://github.com/adoodevv/so101_ros2)

確認は商品ページと公開資料に基づく。実機での組み合わせと、シミュレーションの起動は未検証。
