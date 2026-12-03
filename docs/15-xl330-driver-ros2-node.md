# XL330 ドライバーを ROS 2 パッケージに組み込む

[前の実習](14-xl330-driver.md)で確認した C++ ドライバーを、ROS 2 の練習用パッケージ `dxl_test` から読み込む。今回は `test_motors` がビルドでき、`ros2 run` で起動して終了するところまでを確認する。この段階の `main()` は `0` を返すだけなので、実機なしで試せる。

実装は [次の実習](16-xl330-driver-test.md) に進んでいる。現在の `test_motors` を実行するときは、そちらのポートとモード指定を使う。

## ファイルの役割

| ファイル | 役割 |
|---|---|
| [include/dxl_test/xl330_driver.hpp](../src/dxl_test/include/dxl_test/xl330_driver.hpp) | 講座の C++ ドライバー。サーボとの通信や単位変換を担当する |
| [src/test_motors.cpp](../src/dxl_test/src/test_motors.cpp) | `rclcpp` とドライバーのヘッダーを読み込む、練習用の実行ファイルの入口 |
| [package.xml](../src/dxl_test/package.xml) | `ament_cmake`、`rclcpp`、`dynamixel_sdk` への依存を宣言する |
| [CMakeLists.txt](../src/dxl_test/CMakeLists.txt) | `test_motors` のビルド方法とインストール先を指定する |

CMake の `target_include_directories(test_motors PRIVATE include)` で、コンパイラがパッケージ内の `include/` を探す。これで `#include "dxl_test/xl330_driver.hpp"` が使える。依存パッケージは `ament_target_dependencies` で実行ファイルに関連付ける。実行ファイルを `lib/dxl_test/` にインストールすると、`ros2 run` から見つけられる。 [ROS 2 Jazzy の ament_cmake 公式資料](https://github.com/ros2/ros2_documentation/blob/jazzy/source/How-To-Guides/Ament-CMake-Documentation.rst)

## WSL でビルドして確認する

確認環境は WSL の Ubuntu 24.04.5、ROS 2 Jazzy、GCC 13.3。Dynamixel SDK 4.0.3 はインストール済みだった。SDK が見つからない環境では、Ubuntu 側で `sudo apt install ros-jazzy-dynamixel-sdk` を実行する。

ワークスペースのルートで実行する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select dxl_test --cmake-args \
  -DPython3_EXECUTABLE=/usr/bin/python3 \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
source install/setup.bash
ros2 pkg executables dxl_test
ros2 run dxl_test test_motors
echo $?
```

ビルド結果は `1 package finished`。実行ファイル一覧に `dxl_test test_motors` が表示され、起動時の出力なしで終了コード `0` を確認した。サーボへの接続と操作は次の実習の範囲。

## VS Code で include に赤線が出たら

先に上のコマンドでビルドし、コンパイラがヘッダーを読み込めるか確認する。ビルドが成功してエディターにだけ赤線が残る場合は、C/C++ 拡張機能の **Compile Commands** に `build/dxl_test/compile_commands.json` を指定すると、エディターも実際のビルドと同じ検索パスを参照できる。
