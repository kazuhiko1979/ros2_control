# ros2_control の全体像とモックで始める実習

前回は [ROS 2 Jazzy と ros2_control の環境準備](05-ros2-installation.md)。次の実習では、講座が提供する移動ロボットの URDF を含む ROS 2 パッケージに `ros2_control` の設定を追加する。

## 講座の進め方

1. レッスンは順番に進め、動画に合わせて自分でもコードを書く。詰まったときは、各セクション末尾の配布コードと比較する。
2. セクション5の課題は、解答動画を見る前に自分で試す。
3. 講座と異なる機材を使う場合も、セクション3のドライバーとセクション4のハードウェアインターフェースを学ぶ。実習はモックや Gazebo で進め、後で自分の機器に合わせて実装する。
4. 一通り実装したら各セクションの導入動画を見直し、構成要素とコードを対応づける。

## アプリケーションの指令が機器に届くまで

```mermaid
flowchart LR
    app["上位アプリケーション"] -->|車体の目標速度| controller["コントローラー"]
    controller -->|車輪の目標角速度| interface["ハードウェアインターフェース"]
    interface --> driver["機器ドライバー"]
    driver --> hardware["モーター・センサー"]
    hardware -.->|計測値| driver
    driver -.-> interface
    interface -.->|車輪の位置・速度| controller
```

| 構成要素 | 役割 |
|---|---|
| 上位アプリケーション | ナビゲーションなどが、車体をどの速度で動かすかを指示する |
| コントローラー | 車体の速度を各車輪の目標速度に変換する。アーム用のコントローラーでは、軌道の通過点間を補間するものもある |
| ハードウェアインターフェース | `ros2_control` に指令と状態のインターフェースを公開する。`write()` で指令を機器へ渡し、`read()` で計測値を取り込む |
| 機器ドライバー | シリアル、I²C、CAN などで機器と通信し、機器固有の指令や計測値を扱う。講座では再利用しやすいように C++ のドライバーとハードウェアインターフェースを分ける |

**Controller Manager** はコントローラーのロードと有効化を管理し、コントローラーが必要とするインターフェースを、Resource Manager が管理するハードウェアコンポーネントのインターフェースに対応づける。制御周期ごとに `read → update → write` を実行する。インターフェースの組み合わせに応じて、台車・アーム・センサーなどを同じシステムで扱える。 [Jazzy のアーキテクチャ](https://control.ros.org/jazzy/doc/getting_started/getting_started.html#architecture) · [関節軌道コントローラー](https://control.ros.org/jazzy/doc/ros2_controllers/joint_trajectory_controller/doc/userdoc.html)

## 差動二輪で見る単位とフィードバック

1. 上位アプリは、車体の前進速度を `m/s`、旋回速度を `rad/s` で指定する。Jazzy の `diff_drive_controller` のトピック入力は `~/cmd_vel`（`geometry_msgs/msg/TwistStamped`）で、`twist.linear.x` と `twist.angular.z` を使う。
2. コントローラーは車輪半径と左右の車輪間の距離から、左右それぞれの車輪の角速度指令（`rad/s`）を計算する。たとえば半径 0.05 m の車輪で 0.20 m/s の直進を指令すると、両輪は 4 rad/s になる。
3. 機器側が RPM を使う場合は、ドライバーまたはハードウェアインターフェースで単位を変換する。同じ軸の 4 rad/s は約 38.2 RPM。モーター軸と車輪軸が異なる場合は減速比も考慮する。
4. コントローラーは通常、車輪の位置、または設定に応じて速度を読み取り、オドメトリを計算する。車輪速度を目標値に追従させるフィードバック制御は、機器側のモーター制御などが担当する。 [Jazzy の差動二輪コントローラー](https://control.ros.org/jazzy/doc/ros2_controllers/diff_drive_controller/doc/userdoc.html)

## 最初の実習ではモックを使う

`mock_components/GenericSystem` をハードウェアプラグインに指定すると、実機や機器ドライバーを用意する前に、コントローラーの起動、関節名の対応、指令と状態の流れを確認できる。モックは指令を理想化された状態に反映する。例えばタイヤの滑り、重力、接触の影響を確認する段階では Gazebo を使う。 [モックコンポーネント](https://control.ros.org/jazzy/doc/ros2_control/hardware_interface/doc/mock_components_userdoc.html) · [Gazebo 連携](https://control.ros.org/jazzy/doc/gz_ros2_control/doc/index.html)

## このワークスペースでの確認

Ubuntu 24.04.5 LTS（x86_64）、ROS 2 Jazzy の環境で、次のコマンドを実行した。

```bash
ros2 pkg prefix diff_drive_controller
ros2 pkg prefix hardware_interface
rg -n -g '*.xml' -F 'mock_components/GenericSystem' /opt/ros/jazzy/share/hardware_interface
```

両方のパッケージとモックプラグインの登録が見つかることを期待し、実際に両コマンドが `/opt/ros/jazzy` を返し、XML に `mock_components/GenericSystem` の登録があることを確認した。講座の URDF パッケージの取り込みと、モックでの起動・指令確認は次の実習で行う。
