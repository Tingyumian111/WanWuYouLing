# 万物有灵 · 初识

Godot 4.8 Standard 的独立 2D 观察实验，版本 0.2.0。初始山谷边长 300 米，投放 200 只灵兔、80 棵树、400 颗果子和 60 块岩石。布置时无法落地的果子会被跳过。观察时间与画面时间分开，1 日为 24 模拟秒。

- 试玩解压版请打开 WanWuYouLing-Neural.exe。工程版请运行 [观察灵兔.cmd](观察灵兔.cmd)，或在 Godot 中打开 [project.godot](project.godot) 按 F5。
- 先看左上角的「记忆实验」，再挑一只兔子，暂停后打开「大脑 → 查看感知与记忆对照」。点 N 可以在同一初始种子上换网络。每局可自行演化到灭绝。达到 1,300 只会保护暂停。
- [操作](docs/从这里开始.txt) · [实验结果](docs/实验记录.md) · [定向测试](docs/paths.csv) · [记忆测试](docs/memory_test.csv) · [长期观察](docs/valley_40_days.csv)
- 存档目录为 %APPDATA%\WanWuYouLingNeural。不会修改初生版工程和存档。系统会拒绝模型签名不匹配的旧实验档，避免加载后悄悄换掉整个种群的策略。

## 大脑能拿到什么

一次决策输入 96 个数。14 个身体和交互信号，9 条地形射线各报告距离和截断高度，8 个感知位置各有 8 个相对特征。位置按近到远保留两个可见灵果、两只异性、一只同性、一棵树、一块石头和最近的声源。声源用 2 米格近似。行动层可引用看见的对象，编号与绝对坐标不进入神经网络。

视距 20 米，听距上限 16 米。近身 1.6 米内允许感知身后，仍检查遮挡。以圆形地面轮廓和视线高度近似遮挡。站地时观测高度截在 1.1 米，腾空时随身体上移。模型只知道可见的部分。图上的 V 范围是概略轮廓，右侧的感知记录来自实际决策。没有三维树冠、枝条结构和抬头动作。

每只灵兔每模拟秒抽取两次动作，世界每秒推进六步。同一套 4,431 参数的网络有 12 维 GRU、38 个动作输出和一个价值输出。身体只屏蔽无法执行的选项，仍能选择停留、转向、跑、跳、靠近不同目标、咬树或咬石、邀请、接受、拒绝、忽略等。走向可见目标只使用当时的方向，不追踪视野外的目标。没有自动寻路、自动喂食、强制配对和传灵。

种族的成年体力、感官、寿命和记忆维度相同。雌雄双方发出并接受邀约后，雌兔支付 50 点精神力，雄兔支付 30 点。雌兔的邀约或接受动作包含独仔或双仔选择。幼兔从六成身体能力开始，出生记忆清零。38 个动作各有一个可遗传的输出偏置，逐项择一继承，开启变异时各有 10% 概率扰动，限制在正负 0.85 之间。开局共用训练好的网络，游戏中不更新权重。不同家系依靠真实存活和繁殖改变偏置分布。

## 训练与复现

游戏离线运行无需 Python。训练采用本机 CPU、三个无界面 Godot 进程与 Python 3.12、NumPy 2.3.5。批次通过本地临时目录交换。推理和训练用同一份 Godot 感知与身体代码，Python 对整段轨迹做 PPO、优势估计与沿时间反向传播。训练脚本会先校验数值梯度，并对照 Godot 与 NumPy 的动作概率和价值预测。

训练时按实际补充的精神力、成长、成功配对给予正反馈，对耗能、碰壁、伤害、死亡等扣分。额外的遮挡练习只按吃果结果计分。综合训练还对探索半径首次扩大给予少量正反馈，重复绕圈不会重复得分。训练状态中没有果子坐标提示、交配脚本或演示标签。配对成功有人工奖励，无法据此声称繁殖意愿完全由自然选择产生。

在工程根目录使用带 NumPy 的 Python 运行以下命令。所有新结果在 .lab，脚本不会自动替换游戏模型。以下命令的训练总轮数参与学习率衰减。观察版使用中途保存的权重。

```powershell
python trainer/train.py --steps 210 --workers 3 --name trained
python trainer/train.py --steps 235 --workers 3 --lr .008 --epochs 4 --name recall --delay
python trainer/train.py --steps 240 --workers 3 --lr .008 --epochs 4 --delay --roam --name forest
python trainer/train.py --resume .lab/forest_125.f32 --seed 541091 --steps 75 --workers 3 --lr .004 --epochs 3 --name range --roam --delay --plains
```

常规训练对应 trained_210，左右遮挡对应 recall_235，综合训练对应 range_25。清空组使用综合版同一套权重，每次前向计算前把旧记忆置零。初始网络为随机种子 170301 的初始化值。清空组对照优先用于判断记忆的影响，其他组还同时改变了训练任务、步数和采样分布。

```powershell
$godot = 'D:\tool\GODOT\Godot_v4.8-stable_win64_console.exe'
& $godot --headless --path . -s tests/invariants.gd
& $godot --headless --path . -s tests/recall.gd
& $godot --headless --path . -s tests/routes.gd
& $godot --headless --path . -s tests/wander.gd
& $godot --headless --path . -s tests/ecology.gd -- valley 5 73129,81004,56683
& $godot --headless --path . -s tests/ecology.gd -- valley 40 73129
& $godot --path . --resolution 1440x900 -s tests/interface.gd
```

实验输出写到 .lab 目录。标识 initial、ordinary、delay、reset、valley 分别指初始、常规、左右遮挡、综合清空、综合。运行 tools/build.ps1 可生成 Windows 包与源码包。运行包附带引擎许可。训练实验可用 --godot 指定其他 Godot 4.8 Standard 路径。
