# Step 0　台車にアームを取り付けて表示する

[アーム実習のイントロ](25-arm-project-intro.md)で確認した配布モデルを、既存の `my_robot_description/urdf/` に取り込んだ。

| ファイル | 追加した内容 |
|---|---|
| [arm.xacro](../src/my_robot_description/urdf/arm.xacro) | アームの土台・前腕・先端の形と、2つの回転関節 |
| [common_properties.xacro](../src/my_robot_description/urdf/common_properties.xacro) | アームのオレンジ色と黄色 |
| [my_robot.urdf.xacro](../src/my_robot_description/urdf/my_robot.urdf.xacro) | アームの読み込みと、台車の `base_link` からアームの `arm_base_link` への固定ジョイント |

固定ジョイントでアームの土台を台車上面に取り付ける。そこから先にある `arm_joint1` と `arm_joint2` は、それぞれ `0〜π/2 rad`（0〜90度）の範囲で曲げられる。

## ビルドと表示

同じWSL端末で、ワークスペースのルートから実行する。

```bash
source /opt/ros/jazzy/setup.bash
colcon build --packages-select my_robot_description --cmake-args -DPython3_EXECUTABLE=/usr/bin/python3
source install/setup.bash

model="$(ros2 pkg prefix --share my_robot_description)/urdf/my_robot.urdf.xacro"
xacro "$model" | rg 'joint name="(mobile_base_arm_joint|arm_joint1|arm_joint2)"'
ros2 launch my_robot_description display.launch.xml
```

RVizで台車の上にアームが表示される。Joint State Publisher GUI の `arm_joint1` と `arm_joint2` のスライダーを動かして、それぞれの関節が曲がることを確認する。この段階の操作はURDFモデルの表示確認。アームの位置指令を扱う `<ros2_control>` の設定は Step 1 で追加する。

## 確認結果

WSL 2、Ubuntu 24.04.5、ROS 2 Jazzy で `my_robot_description` のビルドが成功した。インストール先のXacroを展開し、台車からアームへの固定ジョイント、2つの回転関節と角度範囲、台車のモックプラグインを確認した。RVizの表示とスライダー操作は未確認。
