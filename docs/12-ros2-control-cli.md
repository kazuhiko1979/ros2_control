# ros2 control の一覧コマンドで台車の設定を確かめる

[前回の launch 実習](11-mobile-base-launch.md) で起動したモック台車を、4つのコマンドで確認する。ROS 2 Jazzy、Ubuntu 24.04.5 LTS（x86_64）の環境で実行した。 [Jazzy の CLI 公式資料](https://control.ros.org/jazzy/doc/ros2_control/ros2controlcli/doc/userdoc.html)

## 起動と確認

ビルド済みのワークスペースのルートで起動する。画面なしで一覧を確認するため、検証時は `use_rviz:=false` を指定した。

```bash
source install/setup.bash
ros2 launch my_robot_bringup my_robot.launch.xml use_rviz:=false
```

両コントローラーが有効になったログを確認したら、別ターミナルで次を実行する。

```bash
source "$HOME/project/workspaces/ros2_control/install/setup.bash"
ros2 control list_controllers --claimed-interfaces
ros2 control list_controller_types
ros2 control list_hardware_interfaces
ros2 control list_hardware_components
```

| コマンド | どこを見るか | 実際の結果 |
|---|---|---|
| `list_controllers --claimed-interfaces` | 起動済みのコントローラーと、各コントローラーが使う指令口 | `joint_state_broadcaster` と `diff_drive_controller` がともに `active`。左右輪の速度指令を確保していたのは `diff_drive_controller` |
| `list_controller_types` | Controller Manager が使えるプラグインの型 | この環境では29種類。実習で使う `joint_state_broadcaster/JointStateBroadcaster` と `diff_drive_controller/DiffDriveController` を確認 |
| `list_hardware_interfaces` | 書き込める指令と、読み出せる状態 | 左右輪の `velocity` 指令は両方とも `[available] [claimed]`。状態は左右それぞれ `position` と `velocity` の計4つ |
| `list_hardware_components` | 登録した機器の名前、プラグイン、動作状態 | `MobileBaseHardwareInterface` が `active`。型は `system`、プラグインは `mock_components/GenericSystem`、読み書きは 50 Hz |

**`available` は利用可能、`claimed` はコントローラーが使用中**という意味。車輪1つの同じ指令口に書き込めるコントローラーは同時に1つ。車輪の速さなどを読む状態口は複数のコントローラーで共有できる。一覧の `diff_drive_controller/linear/velocity` と `diff_drive_controller/angular/velocity` は、別のコントローラーと接続するときに使う車体速度の入力口。今回の起動では `cmd_vel` トピックから指令するため、どちらも `unclaimed` だった。 [インターフェースの割り当て](https://control.ros.org/jazzy/doc/getting_started/getting_started.html#controller-manager) · [差動二輪コントローラーの連結用入力](https://control.ros.org/jazzy/doc/ros2_controllers/diff_drive_controller/doc/userdoc.html#references)

## このセクションの振り返り

1. **URDF** で台車の形を定義し、`<ros2_control>` で両輪の速度指令と位置・速度の読み取りを設定する。ジョイント名は URDF と YAML で一致させる。 [URDF の制御設定](08-mobile-base-ros2-control.md)
2. **YAML** でコントローラーを選び、車輪間隔 `0.45 m`、半径 `0.10 m`、基準フレーム `base_footprint` を設定する。制御周期は整数の `50`、オドメトリ配信の設定は小数の `50.0`。 [差動二輪コントローラーの設定](10-diff-drive-controller.md)
3. **launch** で起動して、一覧でコントローラーの `active` と車輪の指令口の `claimed` を確認する。速度指令を送る実習では、続けて車輪速度、オドメトリ、TF を見る。 [起動と動作確認](11-mobile-base-launch.md)
