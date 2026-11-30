# 移動ロボットの URDF を RViz と TF で確認する

[前回の構成図](06-ros2-control-architecture.md) に続き、講座のセクション2で配布される `my_robot_description` を確認する。この回では、制御を追加する前に車体と車輪のモデルが正しく表示され、関節の状態が TF に反映されることを確かめる。

## 配布パッケージの構成

URDF は、車体や車輪などの剛体を **リンク**、リンク間の接続を **ジョイント** として記述する。講座のモデルでは、地面上の基準フレーム `base_footprint` から車体の `base_link` に接続し、`base_link` の子に左右の駆動輪とキャスターを配置する。駆動輪のジョイントは `continuous` で、角度の上限・下限を設けずに回転できる。

| ファイル・フォルダ | 講座で説明された役割 |
|---|---|
| `package.xml` | パッケージの情報と依存関係 |
| `CMakeLists.txt` | `launch/`、`rviz/`、`urdf/` をインストール対象にする |
| `urdf/` | メインの Xacro から共通の色定義と移動台車の定義を読み込む。台車側には寸法、リンク、ジョイント、左右の車輪に共通のマクロがある |
| `rviz/` | RViz の表示設定 |
| `launch/` | モデル表示用の起動設定。講座では `display.launch.xml` を使う |

## 配布コードの取り込みと表示

講座の **Section 2 Starting Code** の `my_robot_description` を `src/` にコピーした。配布元のフォルダには `COLCON_IGNORE` を置き、`colcon` が作業用のコピーだけを検出するようにした。以下はワークスペースのルートから実行する手順。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select my_robot_description --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
ros2 pkg prefix my_robot_description
ros2 launch my_robot_description display.launch.xml
```

期待する動作は、`ros2 pkg prefix` がビルド先を表示し、RViz に車体・駆動輪・キャスターが現れ、Joint State Publisher GUI のスライダーで駆動輪の角度を変えられること。

この環境では CMake が最初に選んだ Python に `catkin_pkg` がなかったため、Ubuntu 標準の `/usr/bin/python3` を指定してビルドした。

## TF とトピックを確認する

表示用の launch が動いている間に、別のターミナルで同じワークスペースの `install/setup.bash` を読み込み、次のコマンドを使う。

```bash
ros2 run tf2_tools view_frames
ros2 run rqt_graph rqt_graph
```

- **TF ツリー**では、`base_footprint → base_link → 各車輪` の親子関係を見る。`view_frames` は TF を収集し、図を PDF に出力する。 [tf2_tools のソース](https://github.com/ros2/geometry2/blob/jazzy/tf2_tools/tf2_tools/view_frames.py)
- **ROS グラフ**では、`joint_state_publisher_gui` が `/joint_states` を発行し、`robot_state_publisher` が購読することを確認する。`robot_state_publisher` は URDF と関節角度から各リンクの変換を計算し、動く関節を `/tf`、固定関節を `/tf_static` に発行する。RViz はその変換を使ってモデルを表示する。 [Robot State Publisher](https://github.com/ros/robot_state_publisher) · [Joint State Publisher](https://github.com/ros/joint_state_publisher)

この launch では GUI が表示用の関節角度を供給する。後続の `ros2_control` 実習では、関節状態の供給を `joint_state_broadcaster` に切り替える。 [Joint State Broadcaster](https://control.ros.org/jazzy/doc/ros2_controllers/joint_state_broadcaster/doc/userdoc.html)

## このワークスペースでの確認結果

Ubuntu 24.04.5 LTS（x86_64）、ROS 2 Jazzy で確認した。

| 実行コマンド | 期待する結果 | 実際の結果 |
|---|---|---|
| `colcon list` と上記のビルドコマンド | `src/` のパッケージだけが認識され、ビルドが完了する | `my_robot_description` を1件検出し、ビルドが成功した |
| `ros2 pkg prefix my_robot_description` | 配布パッケージのインストール先が表示される | ワークスペースの `install/my_robot_description` が表示された |
| `ros2 pkg prefix <パッケージ名>` | 表示・調査に使うパッケージが見つかる | `xacro`、`robot_state_publisher`、`joint_state_publisher_gui`、`rviz2`、`tf2_tools`、`rqt_graph` はすべて `/opt/ros/jazzy` と表示された |
| `xacro "$(ros2 pkg prefix --share my_robot_description)/urdf/my_robot.urdf.xacro"` | 配布された Xacro を URDF に展開できる | 左右の駆動輪が `continuous`、車体とキャスターの接続が `fixed` と出力された |
| `ros2 launch my_robot_description display.launch.xml` | 表示用の3プロセスが起動する | Robot State Publisher の初期化、Joint State Publisher GUI と RViz の起動ログを確認した |
| `ros2 run tf2_tools view_frames --wait-time 6 -o /tmp/ros2-urdf-check.WLfoi2/frames` | 配布モデルの TF ツリーが取得できる | PDF を生成し、`base_footprint → base_link` と `base_link → 左右輪・キャスター` の関係を確認した |
| `ros2 topic echo /joint_states --once` | GUI が左右の駆動輪の角度を発行する | `base_right_wheel_joint` と `base_left_wheel_joint` がともに初期値 `0.0` rad で届いた |

通常の作業環境では既定の ROS ログ先への書き込み、ローカル通信、GUI 接続が制限されていた。起動確認ではログを `/tmp` の一時ディレクトリに出力し、ローカル通信と画面接続が利用できる条件で15秒間起動した。RViz の画面の目視、スライダー操作、`rqt_graph` の画面確認は未実施。
