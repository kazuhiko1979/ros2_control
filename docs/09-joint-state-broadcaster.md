# コントローラーの設定と関節状態の配信

[前回追加した URDF の制御設定](08-mobile-base-ros2-control.md) に続き、`my_robot_bringup` パッケージで Controller Manager と関節状態の配信を設定する。URDF が公開するインターフェースを、起動時に読み込むコントローラーと結び付ける。

## 設定ファイルの読み方

`src/my_robot_bringup/config/my_robot_controllers.yaml` は、ビルド後にパッケージの共有ディレクトリへインストールされる。

```yaml
controller_manager:
  ros__parameters:
    update_rate: 50

    joint_state_broadcaster:
      type: joint_state_broadcaster/JointStateBroadcaster
```

- `update_rate: 50` は状態の読み取り、コントローラーの更新、指令の書き込みを毎秒50回（20 ms 周期）行う設定。 [Controller Manager のパラメーター](https://control.ros.org/jazzy/doc/ros2_control/controller_manager/doc/userdoc.html#parameters)
- `joint_state_broadcaster` は起動時に指定するインスタンス名。`type` は登録されているプラグイン名。YAML で名前と型を宣言し、`spawner` でロードして有効化する。 [Controller Manager の起動ツール](https://control.ros.org/jazzy/doc/ros2_control/controller_manager/doc/userdoc.html#helper-scripts)
- `joints` と `interfaces` は既定値のままにし、利用できる関節状態を配信する。今回のモックでは左右輪の位置と速度が `/joint_states` に届く。Robot State Publisher はこのトピックを購読して TF を更新する。表示専用 launch では、代わりに Joint State Publisher GUI が同じトピックに角度を送っていた。 [Joint State Broadcaster](https://control.ros.org/jazzy/doc/ros2_controllers/joint_state_broadcaster/doc/userdoc.html)

## ビルドと確認

Ubuntu 24.04.5 LTS（x86_64）、ROS 2 Jazzy で検証した。ワークスペースのルートでビルドし、URDF を一時ファイルとして生成する。

```bash
colcon build --packages-up-to my_robot_bringup --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
xacro "$(ros2 pkg prefix --share my_robot_description)/urdf/my_robot.urdf.xacro" > /tmp/mobile-base.urdf
```

以下は別々のターミナルで実行する。`source` の効果は実行したターミナルに限られるため、各端末でワークスペースの設定を読み込む。絶対パスで読み込めば、`~/project` など別のディレクトリからでも実行できる。

### ターミナル1 — Robot State Publisher

```bash
source "$HOME/project/workspaces/ros2_control/install/setup.bash" &&
  ros2 run robot_state_publisher robot_state_publisher /tmp/mobile-base.urdf
```

Jazzy では、URDF ファイルを位置引数で指定すると後方互換の警告が出る。`Robot initialized` が表示されたら、この手順で必要なノードは起動している。

### ターミナル2 — Controller Manager

```bash
source "$HOME/project/workspaces/ros2_control/install/setup.bash" &&
  bringup_share="$(ros2 pkg prefix --share my_robot_bringup)" &&
  ls -l "$bringup_share/config/my_robot_controllers.yaml" &&
  ros2 run controller_manager ros2_control_node --ros-args \
    --params-file "$bringup_share/config/my_robot_controllers.yaml"
```

ROS 2 Jazzy 本体だけを読み込んだ別ターミナルでは、`ros2 pkg prefix --share my_robot_bringup` が `Package not found` となることを確認した。そのコマンドを `--params-file` の中で直接展開すると、検索に失敗しても `/config/my_robot_controllers.yaml` を渡してしまう。上の手順はパッケージと YAML が見つかった時点で Controller Manager を起動する。

### ターミナル3 — ブロードキャスターと関節状態

```bash
source "$HOME/project/workspaces/ros2_control/install/setup.bash" &&
  ros2 run controller_manager spawner joint_state_broadcaster &&
  ros2 topic echo /joint_states sensor_msgs/msg/JointState --once
```

検証ではローカル通信用の ROS ドメインとログ用一時ディレクトリを設定した。

| 実行コマンド | 期待する結果 | 実際の結果 |
|---|---|---|
| 上記の `colcon build` | パッケージがビルドされ、YAML がインストールされる | 2パッケージのビルドに成功し、インストール先の YAML を使って起動した |
| `ros2 run controller_manager spawner joint_state_broadcaster` | ブロードキャスターをロードして有効化する | ロード・設定・有効化に成功 |
| `ros2 param get --no-daemon --spin-time 2 /controller_manager update_rate` | YAML の 50 Hz が読み込まれる | 整数値 `50` を確認 |
| `ros2 control list_controllers` | ブロードキャスターが `active` と表示される | `joint_state_broadcaster` が `active` |
| `ros2 topic echo /joint_states sensor_msgs/msg/JointState --once` | 左右輪の位置と速度を受信する | 左右輪とも位置と速度が `0.0`。トルクを公開していないため、`effort` は `NaN` |

この回は状態の配信まで。差動二輪コントローラーによる速度指令と起動用 launch は、後続の実習で追加する。
