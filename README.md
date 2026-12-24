# BabaDemo · Qt6 QWidget 版 Baba Is You

一个用 **Qt6 Widgets** 从零实现的 Baba Is You 风格规则解谜游戏。没有 QML，也没有引入游戏引擎；规则解析、推动与碰撞、撤销、关卡 JSON、关卡编辑器、像素贴图动画都在本仓库里完成。

![开始页](docs/screenshots/start.png)

![关卡画面](docs/screenshots/game.png)

> 这是个人学习 / 课程设计项目，不是 Hempuli 的官方版本。素材版权说明见文末。

## 最新版本：第四版

**第四版（本地现版本，2026-12-24）** 是最新版本。它比仓库中 `1st edition`、`2nd edition`、`3rd edition` 的历史源码更新：补上了 `NOT`、`OPEN`、`SHUT` 等文字块，完善了规则解析、推动与碰撞、关卡编辑器和网页版。前三个目录保留下来作为版本记录。

- 第四版源码压缩包：[BabaDemo-GitHub上传包-本地现版本-20261224.zip](./BabaDemo-GitHub上传包-本地现版本-20261224.zip)
- 也可到 [Releases](https://github.com/Danielzhou-o/babaDemo/releases) 下载发布页附件（推荐，带说明和校验信息）。
- 仓库根目录的 `README.md`、`web/`、`docs/screenshots/` 等均为第四版的内容。

## 玩法简介

你扮演一只白色的小生物 BABA。推动场景里的文字块，把它们排成一句完整的规则，就能改变世界：

```text
BABA IS YOU      你就是 BABA
WALL IS STOP     墙挡住去路
FLAG IS WIN      碰到旗子就过关
```

规则不是写死在代码里的。把 `BABA` 换成别的名词，你操控的就会变成别的对象；把 `WIN` 换成 `DEFEAT`，胜利条件也会被改写。

## 特色

- **5 类实体**：BABA、KEKE、BOX、WALL、FLAG。
- **18 种文字块**：5 个名词、10 个状态、`IS`、`NOT`、`AND`。
- **10 个状态**：`YOU`、`MOVE`、`PUSH`、`STOP`、`WIN`、`DEFEAT`、`WEAK`、`SINK`、`OPEN`、`SHUT`。
- **规则系统**：`名词 IS 状态`、`名词 IS 名词`、`NOT` 否定和 `AND` 多目标；只把同一行/列中从名词向右、向下读出的句子当作规则。包含自指规则压制（`NAME IS NAME`）和冲突规则标记（红 ×）。
- **回合结算**：先推 PUSH，再处理 SINK、OPEN/SHUT，再处理 WEAK，最后 STOP；支持推链、边界反弹、MOVE 自动移动和状态延迟一步生效。
- **完整撤销**：`Z` 撤销整个回合；长按 `R` 约 1 秒重开。
- **开始页**：7 个关卡卡片，支持双击游玩、右键编辑/重命名/复制/删除、长按拖动排序，右上角 `!` 查看玩法说明。
- **内嵌关卡编辑器**：放置实体和文字、设置朝向、更换背景色、框选裁剪、适配画面、保存 JSON。
- **像素贴图动画**：231 张 24×24 贴图；待机循环、按方向区分、移动差异、墙体四邻接自动拼接、移动粒子。
- **网页版**：`web/` 中提供 HTML + Canvas + 原生 JavaScript 的移植版，手机和桌面均可游玩（不含编辑器）。

## 下载与运行

### 下载第四版

从 [Releases](https://github.com/Danielzhou-o/babaDemo/releases) 下载 `BabaDemo-第四版源码-20261224.zip`（或仓库根目录的上传包），解压后进入里面含 `BabaDemo.pro` 的目录即可。

也可以：

```powershell
git clone https://github.com/Danielzhou-o/babaDemo.git
```

仓库只提供源码，不包含已编译的 `exe`。按照下面的步骤用 Qt 构建后即可运行。

### 环境要求

- Windows 10/11
- Qt 6.5 或更新版本（实测 **Qt 6.12.0 MinGW 64-bit**）
- 只需要 Qt Core / GUI / Widgets；不需要其他第三方库

### 用 Qt Creator 构建

1. 在 Qt Creator 中打开 `BabaDemo.pro`。
2. 选择带 Qt 6 的 MinGW 64-bit kit。
3. 点击构建并运行——可执行文件会输出到工程根目录的 `bin/BabaDemo.exe`。

### 用 qmake 命令行构建

在工程根目录（含 `BabaDemo.pro` 的目录）执行：

```powershell
mkdir build
cd build
qmake ..\BabaDemo.pro
mingw32-make -j8
cd ..
.\bin\BabaDemo.exe
```

`assets/` 与 `levels/` 留在工程根目录即可，程序会自动在工程目录中寻找资源。仓库也带有可选的 `CMakeLists.txt`（输出目录同样为根目录的 `bin/`），但主构建方式为 qmake。

### 制作 Windows 独立包（可选）

```powershell
windeployqt --release --no-translations bin\BabaDemo.exe
Copy-Item -Recurse assets,levels bin\
Compress-Archive -Path bin\* -DestinationPath BabaDemo-Windows-x64.zip
```

把 `bin/` 整个复制走即可单独运行：`assets/`、`levels/` 要和 exe 在同一目录。源码中已有 `assets/`、`levels/` 时无需重复复制。

## 操作说明

| 场景 | 操作 | 作用 |
| --- | --- | --- |
| 游戏 | `WASD` / 方向键 | 移动所有带 `YOU` 的实体；带 `MOVE` 的实体也会自动移动 |
| 游戏 | `Space` | 等待一回合：YOU 不主动移动，但 MOVE 仍会执行 |
| 游戏 | `Z` / `Backspace` | 撤销上一步，恢复整个回合前的局面 |
| 游戏 | 长按 `R` 约 1 秒 | 重开当前关 |
| 游戏 | `Esc` | 返回关卡列表（编辑器内会先问是否保存） |
| 开始页 | 双击 | 进入关卡 |
| 开始页 | 右键 | 编辑、重命名、复制、删除关卡 |
| 开始页 | 长按拖动 | 调整关卡顺序 |
| 开始页 | 右上角 `!` | 查看玩法说明 |
| 编辑器 | 左键 | 放置当前选中的对象或文字；选择橡皮擦后擦除 |
| 编辑器 | 右键实体 | 打开菜单：编辑属性、修改朝向、删除 |
| 编辑器 | 中键 / 右键空白拖动 | 平移画布 |
| 编辑器 | 顶部按钮 | 背景颜色、框选范围（裁剪关卡边界）、适配画面、保存 JSON |

## 规则速查

- **名词**：`BABA`、`KEKE`、`BOX`、`WALL`、`FLAG`
- **状态**：`YOU`、`MOVE`、`PUSH`、`STOP`、`WIN`、`DEFEAT`、`WEAK`、`SINK`、`OPEN`、`SHUT`
- **连接词**：`IS`、`NOT`、`AND`
- `名词 IS 状态`：让该类对象获得对应属性；`名词 IS 名词`：把该类对象变成另一类对象。
- `NOT` 是否定词（如 `WALL IS NOT STOP`）；`AND` 可以把多个状态接在同一句规则里。
- 被其他规则压制的规则会在棋盘上标记红 ×。
- 当前版本的可用文字块以上表为准；具体关卡数据可以在 `levels/` 中直接查看。

## 关卡

桌面版内置 7 个关卡（写在 `levels/` 中）：

| # | 文件 | 尺寸 | 实体数 |
| --- | --- | --- | --- |
| 1 | `levels/test1.json` | 17 × 13 | 59 |
| 2 | `levels/test2.json` | 17 × 13 | 77 |
| 3 | `levels/test3.json` | 17 × 13 | 63 |
| 4 | `levels/test4.json` | 17 × 13 | 61 |
| 5 | `levels/test5.json` | 22 × 16 | 61 |
| 6 | `levels/test6.json` | 22 × 16 | 61 |
| 7 | `levels/test7.json` | 29 × 21 | 119 |

关卡顺序记录在 `levels/.order.json`。如果想恢复默认关卡，退出游戏后删除 `levels/` 里的关卡 JSON、`.order.json` 和 `.seeded`，再重新启动即可（程序会重新生成内置关）。

## 关卡编辑器

在开始页右键一个关卡选择“编辑”，或点击“+ 新建关卡”，即可进入编辑器。

- 左侧是调色板：物体、名词文字、状态词、连接词和橡皮擦。
- 左键在网格中放置选中的内容；右键已有实体可以改属性、朝向或删除。
- 顶部可以设置背景色、框选关卡范围、适配画面并保存为 JSON。
- 编辑器产出的 JSON 与游戏关卡使用同一套格式，保存后即可在开始页双击游玩。

## 项目结构

```text
BabaDemo.pro / CMakeLists.txt   构建入口（以 qmake 为主）
main.cpp                        程序入口
game.h/.cpp                     领域模型、规则解析、回合与碰撞
levelrepository.h/.cpp          JSON 关卡读写、默认关卡、排序
entitypainter.h/.cpp            贴图加载、染色、动画与文字块
boardwidget.h/.cpp              棋盘渲染、输入、移动粒子
levelselectwidget.h/.cpp        开始页与关卡列表
editorcanvas.h/.cpp             编辑器画布
leveleditorwidget.h/.cpp        编辑器页面与属性对话框
widget.h/.cpp                   主窗口、页面切换和底栏
assets/sprites/                 231 张 24×24 像素贴图
assets/baba.ico                 程序图标
levels/                         7 个桌面关卡 + .order.json
web/                            网页版（HTML / Canvas / JS）
docs/screenshots/               README 使用的运行截图
```

## 网页版

`web/` 是独立的浏览器移植版，纯静态页面、无需安装 Qt、也无需后端：

```powershell
cd web
node server.js
# 打开 http://127.0.0.1:8080/
```

也可以双击 `web/start_server.cmd`，或直接打开 `web/index.html` 离线游玩。网页版自带 8 个关卡，支持完整规则、贴图动画、玩法说明、通关记录和手机触屏操作；不包含关卡编辑器。更多说明见 [web/README.md](web/README.md)。

## 常见问题

**Q：为什么界面里的字显示成方框？**
A：通常是没有选对 Qt 的 kit 或运行环境不完整。请使用 Qt 6 的 MinGW 64-bit kit 从源码运行；如果制作独立包，先执行 `windeployqt`。

**Q：构建成功了，但 exe 在哪里？**
A：工程配置了 `DESTDIR = $$PWD/bin`，可执行文件在工程根目录的 `bin/BabaDemo.exe`。请从工程根目录运行它，不要在旧的构建目录中找其他历史 exe。

**Q：打开游戏只有 3 个关卡？**
A：这说明 exe 没有找到 `levels/`，正在使用程序内置的三关。请确认 `levels/` 位于工程根目录，且通过 `bin/BabaDemo.exe` 或 Qt Creator 中的项目运行；如果制作了独立包，确保 `levels/`、`assets/` 与 exe 在同一目录。

**Q：想改关卡、加自己的规则？**
A：可以直接编辑 `levels/*.json`，或用游戏内编辑器创建关卡后保存。规则由棋盘上的文字位置决定，不需要改代码。

**Q：仓库里的 1st / 2nd / 3rd edition 是什么？**
A：是前三个历史版本的源码目录，保留用于对照。最新内容以第四版和根目录文件为准。

## 更新记录

- **第四版 · 2026-12-24**：本地现版本源码；新增 `NOT`、`OPEN`、`SHUT`、`AND`；7 个关卡、231 张贴图、14 个截图与文档脚本；已有撤销、关卡编辑器和网页版。
- 1st–3rd edition：早期课程设计版本，仍保留在仓库中。

## 致谢与版权

- 游戏玩法与视觉概念来自 **Baba Is You**，原作者 **Hempuli**。
- `assets/sprites/` 与 `web/assets/` 中的贴图仅供参考和学习；版权归原作者所有。本项目为个人学习 / 课程设计项目，请勿用于商业发布或把贴图单独二次分发。
- 规则引擎、关卡数据、关卡编辑器、界面、构建与测试代码为项目自行实现。
- 如果只公开代码、不希望附带原始素材，请删除 `assets/sprites/` 与 `web/assets/`，并保留上述版权说明。
