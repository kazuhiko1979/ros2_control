# 移動台車のハードウェアインターフェースをプラグインとして登録する

[前の実習](19-mobile-base-hardware-implementation.md)で実装したクラスを、`pluginlib` が実行時に読み込めるようにした。

## 登録に使う3つのファイル

- [mobile_base_hardware_interface.cpp](../src/my_robot_hardware/src/mobile_base_hardware_interface.cpp) の末尾で `PLUGINLIB_EXPORT_CLASS` を呼び、移動台車のクラスを `hardware_interface::SystemInterface` のプラグインとして公開する。
- パッケージ直下の [my_robot_hardware_interface.xml](../src/my_robot_hardware/my_robot_hardware_interface.xml) は、検索用の名前と C++ のクラスを対応付ける。
- [CMakeLists.txt](../src/my_robot_hardware/CMakeLists.txt) では `pluginlib_export_plugin_description_file(hardware_interface my_robot_hardware_interface.xml)` で XML をインストールし、ROS 2 のパッケージ索引へ登録する。依存関係は [package.xml](../src/my_robot_hardware/package.xml) にも追加した。

| XML の項目 | 今回の値 |
|---|---|
| ライブラリの `path` | `my_robot_hardware`。Linux で読み込むファイルは `libmy_robot_hardware.so` |
| 検索用の `name` | `my_robot_hardware/MobileBaseHardwareInterface` |
| C++ の `type` | `my_robot_hardware::MobileBaseHardwareInterface` |
| 基底クラスの `base_class_type` | `hardware_interface::SystemInterface` |

controller manager でこのプラグインを使う段階では、URDF の `<plugin>` に XML の `name` を指定する。 [ROS 2 Jazzy のハードウェア実装ガイド](https://control.ros.org/jazzy/doc/ros2_control/hardware_interface/doc/writing_new_hardware_component.html)

## ビルドと確認結果

WSL 2 の Ubuntu 24.04.5、ROS 2 Jazzy で、ワークスペースのルートから実行した。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select my_robot_hardware --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
```

ビルドは `1 package finished`。インストールされたプラグインを一時確認プログラムから検索し、`pluginlib::ClassLoader<hardware_interface::SystemInterface>` の `createSharedInstance()` でクラスを生成した。期待どおり `Loaded my_robot_hardware/MobileBaseHardwareInterface` と表示された。この確認の範囲はクラスの生成まで。controller manager を使った起動と実機通信は未確認。
