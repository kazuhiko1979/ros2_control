# ROS 2 Jazzy と ros2_control の環境準備

講座の環境は **Ubuntu 24.04 LTS（Noble）と ROS 2 Jazzy Jalisco**。字幕の「Jesse」は Jazzy を指す。Ubuntu のバージョンが異なる場合は、使う ROS 2 ディストリビューションの対応 OS を確認する。 [ROS 2 の対応環境（REP-2000）](https://www.ros.org/reps/rep-2000.html)

## 新しい環境にインストールする場合

ROS 2 の公式 Ubuntu 手順に沿って、UTF-8 ロケールを確認し、Ubuntu の Universe と ROS 2 の APT リポジトリを設定する。ROS 2 のリポジトリ設定には公式手順の `ros2-apt-source` を使う。次のコマンドはリポジトリ設定後に実行する。 [ROS 2 Jazzy の Ubuntu インストール手順](https://docs.ros.org/en/Jazzy/Installation/Ubuntu-Install-Debs.html)

```bash
sudo apt update
sudo apt install ros-jazzy-desktop ros-dev-tools
sudo apt install ros-jazzy-ros2-control ros-jazzy-ros2-controllers
```

講座では RViz などを含む Desktop を使う。`ros-dev-tools` は開発ツール用。`ros-jazzy-ros2-control` は Controller Manager やハードウェアインターフェースを提供し、`ros-jazzy-ros2-controllers` は関節軌道コントローラーなどを提供する。 [ROS 2 のインストール手順](https://docs.ros.org/en/Jazzy/Installation/Ubuntu-Install-Debs.html) · [ros2_control のインストール手順](https://control.ros.org/jazzy/doc/getting_started/getting_started.html)

Bash で ROS 2 を使うには、ターミナルで次を実行する。毎回自動で読み込むなら、同じ行を `~/.bashrc` に置く。 [ROS 2 の環境設定](https://docs.ros.org/en/Jazzy/Installation/Ubuntu-Install-Debs.html#setup-environment)

```bash
source /opt/ros/jazzy/setup.bash
```

## このワークスペースでの確認結果

確認環境は Ubuntu **24.04.5 LTS**（x86_64）、ROS 2 **Jazzy**。インストールコマンドは実行せず、次のコマンドで既存環境を確認した。

| 実行コマンド | 期待する動作 | 実際の結果 |
|---|---|---|
| `cat /etc/os-release`・`uname -m` | OS とアーキテクチャが分かる | Ubuntu 24.04.5 LTS、x86_64 |
| `printf '%s\n' "$ROS_DISTRO"` | 読み込まれた ROS 2 の名前が表示される | `jazzy` |
| `dpkg-query -W ros-jazzy-ros2-control ros-jazzy-ros2-controllers` | 両方のパッケージのバージョンが表示される | 上流バージョンは **4.48.1** と **4.42.1** |
| `ros2 pkg prefix controller_manager`・`ros2 pkg prefix joint_trajectory_controller` | ROS 2 が両パッケージを見つける | どちらも `/opt/ros/jazzy` |
| `ros2 control --help` | 制御用のサブコマンド一覧が表示される | ヘルプの表示を確認 |
| `command -v colcon code terminator gz` | 各コマンドのパスが表示される | 4つとも検出。`code` は VS Code Server のリモート CLI |

この環境は `ros-jazzy-ros-base` と `python3-colcon-common-extensions` を使用している。`ros-jazzy-desktop` と `ros-dev-tools` のメタパッケージは未導入だが、今回の制御パッケージと CLI の確認は完了した。`gz` コマンドは見つかったが、Gazebo 連携用の `ros-jazzy-gz-ros2-control` は未導入。Gazebo の準備は講座の該当回で行う。コントローラーの起動や実機の動作確認は今後の実習で行う。 [Gazebo 連携の公式資料](https://control.ros.org/jazzy/doc/gz_ros2_control/doc/index.html)

## 講座で使う任意の開発ツール

- **VS Code** は `sudo snap install --classic code` で導入できる。作業フォルダを開くコマンドは `code .`。講座では ROS と CMake の拡張を使う。講座で紹介された Microsoft の ROS 拡張は現在アーカイブされており、後継として Robot Developer Extensions が案内されている。 [VS Code の Linux インストール手順](https://code.visualstudio.com/docs/setup/linux) · [ROS 拡張の案内](https://github.com/ms-iot/vscode-ros/issues/1306)
- **Terminator** は `sudo apt install terminator` で導入できる。既定の分割操作は `Ctrl+Shift+O` が上下、`Ctrl+Shift+E` が左右。 [Terminator の操作ガイド](https://gnome-terminator.readthedocs.io/en/latest/gettingstarted.html)
