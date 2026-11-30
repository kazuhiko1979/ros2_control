# 参考動画 ― SO-101 の組み立てから模倣学習まで

Brogan M. Pratt による SO-101 の入門動画。リーダーとフォロワーの2本のアームを組み立て、人が操作した動作を記録し、そのデータから学習したモデルで実機を動かす流れを紹介している。 [SO101 FULL BEGINNER COURSE: build & train AI robotic arms (2.5 hours)](https://www.youtube.com/watch?v=p6YIkDhPNyo)

| 動画の位置 | 内容 |
|---|---|
| [18:40](https://www.youtube.com/watch?v=p6YIkDhPNyo&t=1120s) | リーダーとフォロワーの組み立て |
| [1:04:25](https://www.youtube.com/watch?v=p6YIkDhPNyo&t=3865s) | モーターの ID 設定 |
| [1:22:29](https://www.youtube.com/watch?v=p6YIkDhPNyo&t=4949s) | リーダーアームによる遠隔操作 |
| [1:43:40](https://www.youtube.com/watch?v=p6YIkDhPNyo&t=6220s) | カメラ映像と動作データの試験記録 |
| [2:10:51](https://www.youtube.com/watch?v=p6YIkDhPNyo&t=7851s) | 記録したデータから操作モデルを学習 |
| [2:28:31](https://www.youtube.com/watch?v=p6YIkDhPNyo&t=8911s) | 学習したモデルで実機を動かして評価 |

このワークスペースで学ぶ `ros2_control` は、関節へ指令を送り、実際の状態を読み取るための基盤。動画はその先の応用例として、LeRobot で遠隔操作、データ収集、模倣学習、実機評価まで進める流れを扱っている。 [ros2_control 入門](01-introduction.md) · [LeRobot 公式ガイド](https://huggingface.co/docs/lerobot/main/getting_started_real_world_robot)

SO-101 の実機キットと Gazebo モデルは [秋月電子でそろえる実習機材とシミュレーション](03-akizuki-hardware-options.md) を参照。
