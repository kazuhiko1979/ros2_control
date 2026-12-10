# ハードウェアプラグインをビルドして公開する

[前の実習](20-mobile-base-hardware-plugin.md)で登録したプラグインを、ビルド時に共有ライブラリとして生成し、インストールできるようにした。別の C++ パッケージから使うためのヘッダーと CMake 設定もインストールする。

## ビルド設定の役割

| 設定 | 何をするか |
|---|---|
| `package.xml` の `<depend>` | `rclcpp`、`rclcpp_lifecycle`、`hardware_interface`、`pluginlib`、`dynamixel_sdk` をパッケージの依存として宣言する |
| `find_package()` / `ament_target_dependencies()` | CMake が依存先を探し、ライブラリを作るときに使う |
| `add_library(... SHARED ...)` | C++ の実装から `libmy_robot_hardware.so` を作る |
| `pluginlib_export_plugin_description_file()` | プラグインの名前を検索できるよう、XML を ROS 2 の索引に登録する |
| `install()` | 共有ライブラリとヘッダーをインストールする |
| `ament_export_targets()` / `ament_export_dependencies()` | 別のパッケージへ、ライブラリの使い方と必要な依存関係を公開する |

講座では `ament_export_libraries()` を使う。今回は Jazzy の ament ガイドに沿って CMake ターゲットを公開した。利用側では `find_package(my_robot_hardware REQUIRED)` と `target_link_libraries(利用側のターゲット PRIVATE my_robot_hardware::my_robot_hardware)` で、ライブラリとヘッダーの場所が伝わる。公開ヘッダーが参照する `dynamixel_sdk` も依存の公開対象に含めた。 [CMakeLists.txt](../src/my_robot_hardware/CMakeLists.txt) · [ROS 2 Jazzy の ament_cmake ガイド](https://github.com/ros2/ros2_documentation/blob/jazzy/source/How-To-Guides/Ament-CMake-Documentation.rst#installing)

## ビルド手順

確認環境は WSL 2 の Ubuntu 24.04.5 と ROS 2 Jazzy。ワークスペースのルートで実行する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
```

期待する結果は、全パッケージがビルドされ、インストール後にライブラリへのリンクとプラグインの読み込みができること。

実際のビルド結果は `4 packages finished`。ワークスペースの外に作った一時 CMake プロジェクトで、インストールされたヘッダーを読み込み、公開ターゲットへリンクした実行ファイルが正常終了した。別の確認用実行ファイルを使い、`pluginlib` が登録名 `my_robot_hardware/MobileBaseHardwareInterface` からクラスを生成できることも確認した。controller manager での起動と実機通信は次の実習で確認する。
