# 自作コントローラーをプラグインとして登録する

[前の実習](35-custom-controller-implementation.md) で作った `MyController` を、Controller Manager が登録名で読み込めるようにする。

| ファイル | 追加した設定 |
|---|---|
| [my_controller.cpp](../src/my_robot_controllers/src/my_controller.cpp) | `PLUGINLIB_EXPORT_CLASS` で、C++のクラスを `controller_interface::ControllerInterface` として公開する |
| [my_controller_plugin.xml](../src/my_robot_controllers/my_controller_plugin.xml) | 共有ライブラリ名、プラグインの登録名、C++のクラス名、基底クラスを結び付ける |
| [CMakeLists.txt](../src/my_robot_controllers/CMakeLists.txt) | 共有ライブラリをインストールし、`pluginlib_export_plugin_description_file(controller_interface ...)` でXMLを登録する |
| [package.xml](../src/my_robot_controllers/package.xml) | `pluginlib` を依存パッケージに追加する |

XMLの `name` は、コントローラー設定の `type` に書く `my_robot_controllers/MyController`。XMLの `type` は、C++のクラス名 `my_robot_controllers::MyController` で、エクスポートマクロの第1引数と一致させる。[Jazzyのコントローラー作成ガイド](https://control.ros.org/jazzy/doc/ros2_controllers/doc/writing_new_controller.html)

## ビルドと確認

WSL 2、Ubuntu 24.04、ROS 2 Jazzy で、ワークスペースのルートから実行する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash
```

全5パッケージのビルドに成功した。確認用の一時C++プログラムで `pluginlib::ClassLoader<controller_interface::ControllerInterface>` を使い、インストールされたプラグインを `my_robot_controllers/MyController` の登録名で生成できた。起動設定への組み込みと、角度指令に対するモックでの動作確認は次の実習で行う。
