# ハードウェアインターフェース用のパッケージを作る

セクション4の最初の作業として、`src/my_robot_hardware/` に `ament_cmake` パッケージを作った。ここに、ROS 2 のコントローラーと XL330 ドライバーをつなぐコードを置く。

| パッケージ | 役割 |
|---|---|
| `my_robot_description` | ロボットの形状、関節、`ros2_control` の設定を記述する |
| `my_robot_bringup` | コントローラーの設定と起動手順を管理する |
| `my_robot_hardware` | ハードウェアインターフェースと、それが使うドライバーを置く |
| `dxl_test` | 前のセクションで XL330 ドライバー単体を試した実習用パッケージ |

## 今回追加したファイル

- [xl330_driver.hpp](../src/my_robot_hardware/include/my_robot_hardware/xl330_driver.hpp) は `dxl_test` で使ったドライバーのコピー。ハードウェア側のコードからは `#include "my_robot_hardware/xl330_driver.hpp"` で読み込める。
- [CMakeLists.txt](../src/my_robot_hardware/CMakeLists.txt) では `rclcpp` と `dynamixel_sdk` を探し、同じパッケージのビルド設定で `include/` を参照できるようにした。
- [package.xml](../src/my_robot_hardware/package.xml) にはビルドツールとパッケージの依存関係を記述した。

この段階ではパッケージの準備までを行う。ハードウェアインターフェースのクラスやプラグイン登録は後の実習で追加する。

## 確認結果

WSL の Ubuntu 24.04、ROS 2 Jazzy で、ワークスペースのルートから実行した。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select my_robot_hardware --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
ros2 pkg prefix my_robot_hardware
```

期待する結果は、ビルドが通り、ROS 2 がパッケージの場所を表示すること。実際に `1 package finished` と出力され、`install/my_robot_hardware` の絶対パスが表示された。ヘッダーを読み込めることも、次の構文チェックで確認した。

```bash
printf '#include <my_robot_hardware/xl330_driver.hpp>\n' |
  g++ -std=c++17 -fsyntax-only -x c++ \
    -I src/my_robot_hardware/include -I /opt/ros/jazzy/include -
```
