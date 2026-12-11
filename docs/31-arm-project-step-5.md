# Step 5　アーム用インターフェースをプラグインにする

[Step 4](30-arm-project-step-4.md) で作った `ArmHardwareInterface` を、Controller Manager が名前で読み込めるように登録する。台車とアームは、同じ共有ライブラリ `libmy_robot_hardware.so` に入る。

| 設定箇所 | 役割 |
|---|---|
| [arm_hardware_interface.cpp](../src/my_robot_hardware/src/arm_hardware_interface.cpp) | `PLUGINLIB_EXPORT_CLASS` で、アームのクラスを `hardware_interface::SystemInterface` として公開する |
| [my_robot_hardware_interface.xml](../src/my_robot_hardware/my_robot_hardware_interface.xml) | 台車と同じ `<library>` の中に、アームの `<class>` を追加する |
| [CMakeLists.txt](../src/my_robot_hardware/CMakeLists.txt) | Step 4で追加したアームのC++ファイルを共有ライブラリに組み込み、既存のXMLを公開する |

XMLの `name` は読み込み時に指定する **`my_robot_hardware/ArmHardwareInterface`**。XMLの `type` はC++のクラス名 **`my_robot_hardware::ArmHardwareInterface`** で、エクスポートマクロの第1引数と一致させる。

## ビルドと読み込みの確認

WSL 2、Ubuntu 24.04、ROS 2 Jazzy で、ワークスペースのルートから実行する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select my_robot_hardware --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
```

ビルドは1パッケージ成功した。確認用の一時C++プログラムから、`pluginlib::ClassLoader<hardware_interface::SystemInterface>` の `createSharedInstance()` にアームと台車の登録名をそれぞれ渡し、両方のインスタンスを生成できた。登録名で共有ライブラリからクラスを読み込めることを確認した。

実機プラグインへの切り替え、Controller Manager からの起動、シリアル通信とモーターの動作は Step 6 の確認項目。
