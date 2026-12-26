# 逐光 · 重跑拦截实验

[读第三版报告](../../v3/README.md)　·　[实验记录和指标定义](BuildKit/Beacon/README.md)　·　[返回前两版](../../README.md)

这一目录是《杀死那只妖》0.10.6 的独立模拟和训练部分。Windows 上可在没有 UE、没有 GPU 的环境中运行。它没有图形客户端，不能用来启动完整游戏。

## 先看两段实测

下载 [宝光追猎复盘.html](Showcase/Beacon/宝光追猎复盘.html) 后用桌面浏览器打开。数据在页面里，断网也能拖动进度条。选第一个场景，再选第三个。留意直追的狼何时慢下来，折返时哪只狼离玩家更近。各次试验分别模拟，画面重叠用于比较。

只核对汇总时，在本目录执行以下命令。这个步骤只用 Python 标准库。

```powershell
cd BuildKit/Beacon
python report.py holdout.csv
```

输出中 solo 是 0–3 号场景的合计。front 是抢到前方的次数，hit 为至少一次命中，cut 另按领先距离和命中时限判断。原始 CSV 这三列存的是首次符合条件的逻辑帧，-1 表示没有发生。模式 0 为发布版，5 为同一近身策略搭配快速直追。

## 从头编译并复测

本机复测使用 Windows 64 位、PowerShell 7、Visual Studio 2026 的 C++ x64 构建工具、Python 及 CPU 版 PyTorch 2.10.0、NumPy 2.3.5。构建脚本通过 VSINSTALLDIR 或 vswhere 查找编译器。以下命令均从本目录开始。

```powershell
./BuildKit/Beacon/validate.ps1
```

它会编译 C++20 模拟器并重跑 6,048 场，逐字节核对 CSV。结果单独写入 BuildKit/Beacon/Verify。切换平台、编译器或浮点选项可能引发轨迹分歧。结果有差异时，对比 Verify/report.log 和 [原始统计](BuildKit/Beacon/holdout.log)。

如需继续复测 PPO，先在自己的 Python 环境里安装 PyTorch 和 NumPy。命令会重新跑以上步骤，再从随附的 bite0760.pt 开始，训练 5,600 场短局并与游戏内的 BeaconWeights.inl 比较。完整训练顺序见[训练记录](BuildKit/Beacon/README.md#复现)。

```powershell
./BuildKit/Beacon/validate.ps1 -ReplayPPO
```

## 单独测试记忆，重新生成交互复盘

完成一次编译后，可复用本地的对象文件。以下命令重新生成本地复盘文件。

```powershell
cd BuildKit/Beacon
./build.ps1 -Fast -Checks
./BeaconCheck.exe
./build.ps1 -Fast -Trace
./Trace.exe
python replay.py
```

- [Source/SlayYao/Game](Source/SlayYao/Game) 包含每秒 60 次更新的战斗、移动、道具、地形、感知和决策逻辑。
- [BuildKit/Beacon](BuildKit/Beacon) 包含训练、测量、可视化和复现脚本。两个测试程序从**当前工作目录**寻找权重，请在这里启动。
- [Content/Trail/Hunt](Content/Trail/Hunt) 是两个物种原有策略的二进制参数，新增的选路和近身参数以 C++ 数组编入模拟器。
- [BuildKit/Tools/Contacts](BuildKit/Tools/Contacts) 是地表接触面数据和树干分段碰撞数据，供离线模拟与游戏使用同一地形。石块和倒木等碰撞表使用了 Poly Haven 的 CC0 扫描。相关来源及游戏画面署名见[清单](../../v3/credits.txt)。

