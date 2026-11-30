# ros2_control 入門 ― なぜ使うのか

## 学習の目的

ROS 2 アプリケーションの指令が、コントローラーとハードウェアインターフェースを経由してモーターに届く仕組みを学ぶ。講座では基本構成から始め、C++ のドライバー、カスタムコントローラーとハードウェアインターフェース、実機と Gazebo での動作確認に進む。 [ワークスペースの README](../README.md)

## ドライバーノードで十分な場合

カメラから毎秒数枚の画像を受け取る場合や、スイッチをオン・オフする場合は、ドライバーを ROS 2 ノードに組み込み、用途に応じてトピック、サービス、アクションでアプリケーションとつなげば十分なことがある。

## 短い周期で機器を制御する場合

ロボットアームや移動台車では、センサーやエンコーダーから状態を読み取り、その結果を使って関節や車輪への次の指令を計算する。講義の例では、100 Hz なら 1 周期は 10 ms、500 Hz なら 2 ms。周期内の処理を複数のノードにまたがって行う場合は、ノード間通信の遅延や処理時間のばらつきも考慮する必要がある。

```text
ROS 2 アプリ ── ROS 2 通信 ── ros2_control ── ハードウェア

基本の制御ループ
状態を読む (read) → 指令を計算する (update) → 機器へ書き込む (write)
```

標準的な構成では、アプリケーションとのやり取りに ROS 2 通信を使い、Controller Manager が C++ の制御ループを回す。アプリケーションが目標を送る頻度と、内部ループが回る頻度は別々に考える。100 Hz と 500 Hz は例であり、必要な周期は機器と制御要件によって決まる。 [Controller Manager 公式資料](https://control.ros.org/jazzy/doc/ros2_control/controller_manager/doc/userdoc.html)

## 導入のメリット

- **制御の処理時間を管理しやすい。** 標準的な構成では、ループ内の状態取得・指令計算・書き込みをまとめ、各段階の間でノード間通信を介さずに処理できる。 [ros2_control の構成](https://control.ros.org/master/doc/getting_started/getting_started.html)
- **機器とコントローラーを組み替えられる。** コントローラーは指令計算を担当し、ハードウェアインターフェースは機器の状態取得と指令の書き込みを担当する。必要なインターフェースが揃えば、同じコントローラーを別の機器でも使える。 [ros2_control の構成](https://control.ros.org/master/doc/getting_started/getting_started.html)
- **既存のコントローラーを使える。** アームでは `joint_trajectory_controller` が軌道上の通過点間を補間する。差動二輪の台車では `diff_drive_controller` が車体の速度指令を左右の車輪の速度に変換する。 [関節軌道コントローラー](https://control.ros.org/jazzy/doc/ros2_controllers/joint_trajectory_controller/doc/userdoc.html) · [差動二輪コントローラー](https://control.ros.org/jazzy/doc/ros2_controllers/diff_drive_controller/doc/userdoc.html)
- **Nav2 や MoveIt と連携しやすい。** `ros2_control` の採用は任意で、Nav2 が使うオドメトリや MoveIt が軌道実行に使う `FollowJointTrajectory` アクションは独自の実装でも提供できる。 [Nav2 のオドメトリ設定](https://docs.nav2.org/rolling/configuration_and_development/first_time_robot_setup_guide/odom/setup_odom/) · [MoveIt のコントローラー設定](https://moveit.picknik.ai/main/doc/examples/controller_configuration/controller_configuration_tutorial.html)

Controller Manager や機器ごとのインターフェース設定には学習が必要だが、構成を覚えると別の ROS 2 プロジェクトにも応用できる。

## ワークスペースの初期確認

確認環境は `ros2_control` ワークスペースのルートと GNU Bash 5.2.21（x86_64 Linux）。次のコマンドでルート直下にあるファイルとフォルダを確認した。

```bash
find . -maxdepth 1 -mindepth 1 -printf '%f\n' | sort
```

| 確認項目 | 期待する結果 | 実際の結果 |
|---|---|---|
| プロジェクトの入口 | 学習方針と作業ルールが確認できる | `README.md` と `AGENTS.md` を確認した |
| 学習ノートと実習コード | `docs/` に学習ノート、`src/` に実習用の ROS 2 パッケージを置く | 初期確認時点では両方とも未作成。このノートの保存時に `docs/` を作成した |
| ビルドの生成物 | ビルド後は `build/`、`install/`、`log/` が生成先となる | 初期確認時点ではいずれも見つからなかった |

ほかに Git 管理用の `.git/`、共通エージェント基盤へのリンク `.agent`、開発ツールの設定を置いた `.claude/`、`.codex/`、`.serena/`、`.vscode/` があった。`.agents/` と `.aws/` は初期確認時点で空だった。

このノートは講義内容とフォルダ構成の確認記録。ROS 2 と Gazebo のバージョン確認、ビルド、実機での動作確認は今後の実習で行う。実習では確認環境、実行コマンド、期待する動作、実際の結果を記録する。
