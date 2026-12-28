# FlyBird v2.0.0 — 吉卜力手绘水彩四季环球旅行 (Qt / C++ 版)

本目录为 `FlyBird v1.3.0` 原有 C++ / Qt Widgets 架构（`QGraphicsView` + `QGraphicsScene` + `QTimer` + `qmake`）的 **v2.0.0 环球旅行重构版**，完整移植自吉卜力水彩风 HTML 玩法原型，同时保持根目录原版代码不受影响。

## 模块架构对照

| 文件 | 职责说明 |
| :--- | :--- |
| `flyBird.pro` / `qrc.qrc` | Qt 6 (`widgets` + `multimedia`, C++17) `qmake` 工程与资源清单 |
| `main.cpp` | 程序入口（沿用 `QSettings("HUST-SE", "FlyBird")` 组织/应用标识） |
| `world_tour.h/.cpp` | 8 处四季环球地标（航线 A/B）、4 张四季高空云海、4 套小鸟羽色皮肤、8 项成就定义 |
| `difficulty.h/.cpp` | `DifficultyController::profileForScore`（适配 960×540 横屏走廊的速度与通道间距曲线） |
| `scoreboard.h/.cpp` | 沿用 `ScoreBoard` 接口，扩展分模式最高分、羽色皮肤与成就持久化 |
| `audio.h/.cpp` | 沿用 `AudioManager`（`QSoundEffect`），支持自动回退读取仓库根目录 `../assets/audio/*.wav` |
| `bird.h/.cpp` | `Bird : QGraphicsPixmapItem`，真三帧手绘扇翅、`A/D` 或 `←/→` 水平移动、转场云海自动巡航 |
| `pipe.h/.cpp` | `Pipe : QGraphicsItemGroup`，底部四季水彩树 + 顶部自然横向云团（多尺寸/错落高度）+ 季风护佑星徽 |
| `game.h/.cpp` | `Game : QGraphicsView`（960×540，50Hz），匀速 1.34× 单向取景、三段式物理云幕+高空云海转场、护盾特效与 HUD |

## 核心玩法与特性

- **两轮 8 境四季环球旅行**：
  - **经典航线 A（40 分终点拱门）**：🌸日本 → ☀️埃及 → 🍁法国巴黎 → ❄️瑞士
  - **秘境航线 B（40 分终点拱门）**：🌷荷兰 → 🌊希腊圣托里尼 → 🏮中国长城 → 🌌冰岛
  - **无尽环游**：每 8 分自然切换至下一地标，循环打卡全部 8 处手绘水彩风貌
- **匀速漫游 + 三段式云海转场**：
  - 严格匀速单向取景，无镜像折返与顿挫
  - 换国前自动截断旧季节树木生成；过关后进入「爬升穿云 → 2 秒四季专属高空云海滑翔休息 → 俯冲穿云」三段式物理云幕转场，无白屏、无地面穿帮
- **操作方式**：
  - `Space` / `↑` / `W` / 鼠标左键：振翅起飞
  - `A` / `D` 或 `←` / `→`：水平微调走位
  - `1` / `2` / `3`：切换经典 A / 秘境 B / 无尽模式
  - `C`：切换 4 套小鸟羽色（晴空蓝雀 / 樱花红雀 / 琥珀金雀 / 雪国银雀）
  - `T`：查看成就面板 · `P`：暂停 · `R`：重置 · `M`：静音

## 构建与运行（Qt Creator / qmake）

1. **补齐美术与音效资源**（因 GitHub 文本推送接口限制，30 张水彩图片已打包在随附的 `flybird_qt_inbox.zip` 中）：
   - 将 `flybird_qt_inbox.zip` 内的 `assets/images/`（30 张 `.jpg` / `.png`）解压放入 `inbox/assets/images/`。
   - 音效文件无需复制：`qrc.qrc` 已通过 `alias` 直接复用仓库根目录原有的 `../assets/audio/*.wav`。
2. 使用 **Qt Creator** 打开 `inbox/flyBird.pro`，选择 **Qt 6 MinGW 64-bit**（或 MSVC / Clang 套件），点击 **构建并运行** 即可。
