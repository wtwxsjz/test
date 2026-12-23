# FlyBird

FlyBird 是一个使用 Qt Widgets 和 C++ 实现的 Windows 桌面单机游戏。玩家控制小鸟穿过随机高度的管道，通过空格键维持飞行，并尽可能获得更高分数。项目当前版本为 `1.3.0`，支持离线运行、振翅动画、自动难度增长、无敌道具、最高分保存和原创短音效。

## 功能

- 固定 400×600 游戏场景，窗口大小保持不变。
- `Ready`、`Running`、`GameOver` 三种游戏状态。
- 空格控制开始、跳跃和重开，Esc 或窗口关闭按钮退出。
- 基于重力、跳跃速度和完整 40×40 碰撞盒的运动与碰撞判定。
- 使用三张差分图形成连续振翅动画。
- 管道间隙中心会出现无敌道具，拾取后生成 4 秒保护罩。
- 保护罩可以吸收管道碰撞，并通过全屏闪光、护罩波纹、像素火花和震屏给出反馈。
- 小鸟始终绘制在所有管道上方，不会在碰撞时被管道遮住。
- 上下管道独立碰撞形状，中间通道不会被误判为障碍。
- 每 5 分自动调整管道速度和间隙。
- 当前得分与历史最高得分显示。
- 使用 `QSettings` 保存最高分。
- GameOver 使用半透明暗底和白色文字显示结果。
- GameOver 后 300 ms 输入锁定，避免结束瞬间按下的空格误触重开。
- 跳跃、得分、碰撞和新纪录音效。
- 内嵌图片与音频资源，运行时不需要访问外部文件。

## 操作方式

| 状态 | 空格键 | Esc 键 | 窗口关闭按钮 |
| --- | --- | --- | --- |
| `Ready` | 开始一局 | 退出 | 退出 |
| `Running` | 小鸟跳跃 | 退出 | 退出 |
| `GameOver` | 输入锁定结束后重开 | 输入锁定结束后退出 | 退出 |

进入 `GameOver` 后的前 300 ms 内，游戏忽略全部键盘输入，但操作系统窗口关闭按钮仍然有效。

## 游戏规则

### 小鸟

- 显示和碰撞尺寸为 40×40 像素。
- 水平位置固定为 `x = 100`。
- 重力为 `0.98 px/帧²`。
- 按空格将垂直速度设置为 `-10 px/帧`。
- Running 状态按“上振翅、中间帧、下振翅、中间帧”循环，每 80 ms 切换一帧。
- 按空格时立即切换到上振翅，Ready 和重置状态保持中间帧。
- 顶部到达 `y ≤ 0` 或底部到达 `y + 40 ≥ 600` 时本局结束。

### 管道

- 管道宽度为 50 像素。
- 上管道高度在 `[100, 250)` 内随机生成。
- 上管道使用管道图片的纵向镜像，左右方向不变，使上下管道的光影来自同一侧。
- 新管道生成于 `x = 400`。
- 最后一组管道 `x < 200` 时生成下一组。
- 管道 `x < -60` 时从场景和列表中释放。
- 每根管道保存生成时的速度和间隙，不在飞行途中改变自身参数。

### 自动难度

| 分数 | 管道速度 | 管道间隙 |
| --- | ---: | ---: |
| 0～4 | 5.00 像素/帧 | 180 像素 |
| 5～9 | 5.25 像素/帧 | 175 像素 |
| 10～14 | 5.50 像素/帧 | 170 像素 |
| 15～19 | 5.75 像素/帧 | 165 像素 |
| 20～24 | 6.00 像素/帧 | 160 像素 |
| 25～29 | 6.25 像素/帧 | 155 像素 |
| 30～34 | 6.50 像素/帧 | 150 像素 |
| 35～39 | 6.75 像素/帧 | 150 像素 |
| 40～44 | 7.00 像素/帧 | 150 像素 |
| 45～49 | 7.25 像素/帧 | 150 像素 |
| 50 及以上 | 7.50 像素/帧 | 150 像素 |

间隙在 30 分达到最小值 150 后保持不变。速度在 50 分达到最大值 7.50 后保持不变。

### 无敌道具

- 每个道具位于对应管道间隙的垂直中心。
- 每组管道最多生成 1 个道具。
- 第 4 组管道固定生成本局首个道具。
- 后续每隔 16～24 组管道生成一次，间隔使用随机数决定。
- 玩家漏接道具不会重置后续生成进度。
- 拾取后获得 4 秒保护罩；保护罩存在时再次拾取只刷新为 4 秒，不叠加。
- 保护罩期间与管道相撞不会结束游戏。
- 触发保护时：
  - 保护罩暂时提升到完全不透明。
  - 全屏叠加约 70 ms 的浅青色吸收闪光。
  - 护罩向外扩散到约 1.45 倍，并在 360 ms 内淡出。
  - 生成 16 个 4×4 青白色像素火花。
  - 画面产生约 120 ms、最大 4 像素的震动。
- 同一根管道只触发一次保护反馈。
- 保护罩在管道内部到期时，小鸟离开该管道前不会立即判负。
- 保护罩不会抵消上下边界碰撞。

## 数据保存

历史最高分通过 Qt `QSettings` 保存到当前 Windows 用户注册表：

```text
HKEY_CURRENT_USER\Software\HUST-SE\FlyBird
值名：bestScore
```

`currentScore` 只保存在内存中，每局开始时归零。游戏结束时，仅当本局分数高于原最高分才更新并写入注册表。

删除 `bestScore` 或其值小于 0 时，最高分按 0 处理。

## 音效

项目包含四份原创短音效：

| 文件 | 触发时机 |
| --- | --- |
| `assets/audio/flap.wav` | Running 状态跳跃 |
| `assets/audio/score.wav` | 首次通过一组管道 |
| `assets/audio/hit.wav` | 碰撞进入 GameOver |
| `assets/audio/new_record.wav` | 刷新最高分后 |

音效为 44.1 kHz、16 位 PCM、单声道 WAV，通过 Qt Resource System 嵌入。刷新最高分时，新纪录音效会在碰撞音后延迟 150 ms 播放。

## 技术架构

- 语言：C++
- GUI 与游戏对象：Qt Widgets，Qt Graphics View Framework
- 音效：Qt Multimedia，`QSoundEffect`
- 构建系统：qmake
- 测试过的工具链：Qt 6.12.1、MinGW 15.1
- 配置持久化：`QSettings`

```mermaid
flowchart LR
    App[QApplication] --> Game[Game]
    Game --> Scene[QGraphicsScene]
    Scene --> Bird[Bird]
    Scene --> Pipe[Pipe]
    Game --> Timer[QTimer]
    Game --> Score[ScoreBoard]
    Score --> Settings[QSettings]
    Game --> Audio[AudioManager]
    Audio --> Sound[QSoundEffect]
    Game --> Difficulty[DifficultyController]
```

`Game` 负责状态迁移、输入分派、帧循环、碰撞仲裁和对象生命周期。`Bird`、`Pipe`、`ScoreBoard`、`DifficultyController` 与 `AudioManager` 分别负责小鸟运动、管道几何、计分持久化、难度计算和音效播放。

## 目录结构

```text
flyBird/
├─ assets/
│  ├─ audio/                  # WAV 音效
│  └─ images/                 # 背景、小鸟、管道和结束图片
├─ audio.h / audio.cpp        # 音效管理和播放
├─ bird.h / bird.cpp          # 小鸟运动与贴图
├─ difficulty.h / difficulty.cpp
│                             # 自动难度计算
├─ game.h / game.cpp          # 游戏状态、界面和主循环
├─ pipe.h / pipe.cpp          # 管道生成与碰撞
├─ scoreboard.h / scoreboard.cpp
│                             # 分数与最高分
├─ main.cpp                   # 程序入口
├─ qrc.qrc                    # 内嵌资源清单
└─ flyBird.pro                # qmake 工程
```

## 构建运行

### Qt Creator

1. 安装 Qt 6，并选择包含 Widgets 和 Multimedia 的 MinGW 64 位 Kit。
2. 在 Qt Creator 中打开根目录的 `flyBird.pro`。
3. 选择 Debug 或 Release 配置。
4. 执行构建并运行。

### 命令行

在 Qt 提供的 MinGW 终端中执行：

```powershell
New-Item -ItemType Directory -Force build
Set-Location build
qmake ..\flyBird.pro
mingw32-make release
.\release\flyBird.exe
```

如果 `qmake` 或 `mingw32-make` 不在 `PATH` 中，请改用 Qt 安装目录中的完整路径，与实际使用的 Qt Kit 保持一致。

### 发布

构建完成后可使用 `windeployqt` 收集运行所需的 Qt 动态库和插件：

```powershell
windeployqt .\release\flyBird.exe
```

Qt Multimedia 音效需要对应的多媒体后端和插件随程序一同分发。

## 版本状态

| 版本 | 状态 | 主要内容 |
| --- | --- | --- |
| `1.1.0` | 已完成 | 三态流程、基础界面、碰撞、计分保存、GameOver 输入锁定 |
| `1.2.0` | 已完成 | 自动难度曲线、原创音效、Qt Multimedia 接入 |
| `1.2.1` | 已完成 | 三帧振翅动画、上管道纵向镜像 |
| `1.3.0` | 当前版本 | 无敌道具、保护罩和碰撞吸收反馈 |

后续计划包括开始倒计时、得分视觉反馈和基础设置。

## 素材说明

- `assets/audio/` 中的音效为项目合成资源。
- `assets/images/` 中的图片用于课程项目展示。
- 仓库目前没有独立的 `LICENSE` 文件。公开分发或再发布前，应由项目组补充许可证，并确认图片素材的使用范围。
