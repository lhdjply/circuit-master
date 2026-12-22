# 电路仿真大师（Circuit Master）

跨平台的电路原理图编辑与仿真软件（**Linux / Windows / macOS**），Qt 6 + C++17 +
CMake 开发。目标是覆盖 Multisim 的核心工作流：**画原理图 → 点运行 → 看波形**，
Linux 侧提供 deb 与便携包，Windows 提供安装包与便携 zip，macOS 提供 dmg。

![主界面](docs/screenshots/main.png)

## 特性一览

| 方面 | 内容 |
| --- | --- |
| **画图** | 网格画布、元件拖动吸附、框选、对齐与分布、旋转 / 翻转、撤销重做、多标签页；导线只走直角，拖动元件时连线跟着走 |
| **标注** | 文本框、矩形框、直线、圆形，可调线宽 / 颜色 / 填充 / 字体；不参与网表 |
| **元件** | 36 种：无源件、二极管族、三极管 / MOS / IGBT、运放、光耦、TL431、变压器、OB2362、逻辑门、四种受控源，以及电源、开关（含单刀双掷 / 双刀双掷）、测量器件 |
| **仿真** | 改进节点法（MNA）：直流工作点、瞬态、交流扫频、傅里叶分析；二极管与晶体管牛顿迭代，运放开环增益 / 带宽 / 压摆率 / 失调 / 偏置电流都建模 |
| **观察** | 静态波形（含波特图 / 傅里叶频谱、左右双 Y 轴、CSV / PNG 导出）与动态示波器（连续滚动）；万用表五档位、电压 / 差分 / 电流测试点、测量探针、网络标签 |
| **图纸** | 画布就是一张纸（A5–A1 / 自定义，横竖皆可），网格与双线图框、1:1 打印分页、PDF 导出、自带打印预览 |
| **其它** | 深浅色主题、中英双语、自动保存与崩溃恢复、单实例、应用内检查更新与一键安装 |

## 截图

| 属性编辑 | 运放反相放大器 |
| --- | --- |
| ![属性](docs/screenshots/properties.png) | ![运放](docs/screenshots/opamp.png) |

| 瞬态分析（RC 充电） | 交流扫频（RC 低通，−3 dB @ 1.59 kHz） |
| --- | --- |
| ![瞬态](docs/screenshots/transient_rc.png) | ![交流](docs/screenshots/ac_lowpass.png) |

| 二极管半波整流 | 动态示波器 |
| --- | --- |
| ![整流](docs/screenshots/transient_diode.png) | ![示波器](docs/screenshots/scope.png) |

OB2362 电流模式 PWM 反激电源（220 V → 12 V，含 TL431 + 光耦闭环、RCD 缓冲、辅助绕组）：

![反激电源](docs/screenshots/ac_dc_supply.png)

更多截图见 [`docs/screenshots`](docs/screenshots)：符号细节、接地种类、变压器绕组、
电容反接爆炸特效、直角走线等。

## 快速开始

### 依赖

- CMake ≥ 3.21、C++17 编译器（GCC 11+ / Clang 14+）
- Qt 6.4+：`Core` `Gui` `Widgets` `Charts` `Svg` `Network` `PrintSupport`；
  测试另需 `Test`

```bash
# Debian / Ubuntu / Deepin
sudo apt install build-essential cmake qt6-base-dev qt6-charts-dev libqt6svg6-dev

# macOS（Homebrew）
brew install qt cmake ninja
```

### 构建与运行

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
./build/CircuitMaster
```

macOS 上是 `open build/CircuitMaster.app`；Windows 用 MSYS2（UCRT64）工具链，
CI 里的命令可直接照抄。

### 安装与测试

```bash
sudo cmake --install build --prefix /usr/local   # 可执行文件 + 桌面入口 + 图标 + 示例
ctest --test-dir build --output-on-failure       # 14 个测试二进制
```

测试一个文件一个可执行文件，互不影响：

| 测试 | 覆盖内容 |
| --- | --- |
| `test_core_analysis` | 网表提取、分压 / RC / 整流 / 交流低通 / 逻辑门真值表 |
| `test_core_device` | 半导体器件：二极管、稳压管、LED、三极管、MOS、IGBT、运放、光耦 |
| `test_core_magnetic` | 变压器（单 / 双绕组、同名端）、OB2362 控制器、TL431 基准 |
| `test_core_measure` | 万用表、测试点与探针、信号发生器、受控源、电位器、接地种类 |
| `test_core_model` | 数据模型、工程记数法、JSON 往返、坏文件修复、自动保存 |
| `test_core_update` | 版本比较、更新清单解析、镜像排序、SHA-256 校验 |
| `test_ui_editor` | 画布编辑：选中拖动、旋转、撤销重做、复制粘贴、对齐分布、右键菜单 |
| `test_ui_wire` | 导线：绘制、合并、拐点、拖动、交点、吸附、预览 |
| `test_ui_annotation` | 标注：文本框、矩形 / 直线 / 圆形、样式与选中态 |
| `test_ui_print` | 图纸与打印：页面、PDF 导出、分页、灰度 |
| `test_ui_panel` | 属性面板、元件库分类与图标、取色框 |
| `test_ui_meter` | 万用表读数窗口与七段码 |
| `test_ui_waveform` | 波形监控、自动量程、静态 / 动态示波器 |
| `test_ui_workflow` | 整体流程、检查更新、多标签、单实例、截图核对 |

## 使用指南

启动后是一个空白页。想快速上手，先打开「仿真 → 示例电路」里的任意一个（共 9 个）。

### 画一张图

1. **放元件**：从左侧元件库拖到画布。顶部下拉框按「基础 / 半导体 / 模拟 IC /
   数字逻辑 / 电源 / 开关 / 测量」筛选，每个条目按自己那种图形画图标。接地与网络
   标签在主工具栏上：点按钮，再在画布上点击放置。
2. **连线**：按 `W` 进入连线，或者直接点元件的引脚 —— 鼠标停在引脚上会变成
   十字光标，点引脚就进入连线并从该引脚起笔，画完一条仍留在连线模式，可以接着
   画下一条。移动鼠标继续单击加拐点，**双击或右键结束**；点在已有导线上也会
   直接收笔并出现 T 形交点。走线永远横平竖直：
   斜着拖会自动补一个直角拐点；已经落定的段是实线，拖到光标的那一段是虚线。
   `Esc` 退出布线（已画的线保留）。点导线时只高亮被点中的那一段；按住 `Ctrl`
   点不同线段可以多选（再点一次取消），框选时也只高亮框住的线段；双击导线则
   选中整条折线。多选或框选几段后，按住其中一段可以整体拖动。拖动某一段时只移动
   这一段的两端，相邻段跟着拉长 / 缩短，其它顶点不动；横段只能上下拖、竖段只能
   左右拖，只有一段的导线可以自由平移；一端接引脚的线段会在引脚位置折出直角
   台阶；接在引脚或其它导线上的端点拖身体时会留在原处（线被延长 / 缩短）；
   拖起点 / 终点也按直角走线自动补拐点，不会出现斜线；整根线拖到已有导线上、
   被完全盖住时会自动并掉；只有一段被盖住时也会剪掉那一段，剩下的保留；
   拖一根线时，接在它上面的其它导线端点会跟着走，连接不断；引脚落在导线中间
   或拐角上也会显示交点；拖元件时引脚如果落在导线中间或拐角上，会从原连接点拉出一条线连到引脚，
   补出的线松手时也会合并重叠段。导线画在元件上面（方便点选），但引脚白圈会盖住
   导线，交点在最上层。
   `Del` 只删选中的段，剩下的折线保留。
3. **改参数**：双击元件，或选中后在右侧属性面板修改。数值可以直接带单位：
   `10kΩ`、`4.7µF`、`10mH`、`5V`、`1mA`，不写单位时按元件默认单位。
4. **测量**：从元件库放「电压测试点 TP」「电流测试点 IP」「测量探针 MP」
   或「万用表 XMM」，放在要观察的节点 / 支路 / 导线上。
5. **运行**：按 `F5`。运行只做计算，不自动弹窗 —— 要看曲线点「波形监控」（`F6`），
   静态波形看整段，动态示波器连续滚动。

### 标注与图纸

- 第二行工具栏是标注工具：矩形框 `R`、直线 `L`、圆形 `C`、文本框 `T`。
  图形点两下画出来（按住 Shift 可画正方形 / 正圆 / 正交直线），画完直接选中，
  可以拖角改大小、按空格旋转；文本框放下就能打字（`Enter` 确认、`Alt+Enter` 换行）。
- 它们不是元件：没有引脚、不进网表，只是画在纸上的字和线。
- 图纸尺寸在「文件 → 页面设置」里改（A5–A1 或自定义毫米），网格只画在纸内，
  边界是双实线图框。打开文件后视图会自动按纸张铺满。

### 打印与导出

- 「文件 → 打印」（`Ctrl+P`）：右边就是预览，纸张、方向、比例（适应页面 / 1:1 /
  自定义）、彩色或黑白都在同一个对话框里选；一张纸放不下会自动分页，单页装得下
  就居中。
- 「文件 → 另存为」选 PDF，页面尺寸跟着图纸走。

### 快捷键

| 操作 | 键 | 操作 | 键 |
| --- | --- | --- | --- |
| 新建 / 打开 / 保存 | `Ctrl+N` / `Ctrl+O` / `Ctrl+S` | 撤销 / 重做 | `Ctrl+Z` / `Ctrl+Shift+Z` |
| 剪切 / 复制 / 粘贴 / 删除 | `Ctrl+X` / `Ctrl+C` / `Ctrl+V` / `Del` | 全选 | `Ctrl+A` |
| 选择 / 连线 | `V` / `W` | 旋转 90°（逆时针） | `Space` |
| 矩形框 / 直线 / 圆形 / 文本框 | `R` / `L` / `C` / `T` | 取消 / 清空选择 | `Esc` |
| 运行仿真 / 波形监控 | `F5` / `F6` | 适应窗口 / 适应图纸 | `Ctrl+0` / `Ctrl+Shift+0` |
| 页面设置 / 打印 | `Ctrl+Shift+P` / `Ctrl+P` | 关闭 / 切换标签 | `Ctrl+W` / `Ctrl+Tab` |

全部快捷键都能在「编辑 → 设置 → 快捷键」里改，改完立即生效。

## 元件与模型

| 元件 | 模型与参数 |
| --- | --- |
| 电阻 R / 电位器 RW | 理想 R；电位器是三端可变电阻，总阻值与滑臂位置（0–100 %）可调，滑到端点时那一段按 1 mΩ 兜底 |
| 电容 C / 电感 L | 电容瞬态用后向欧拉伴随模型；元件库分「无极性电容」和「有极性电容」（电解电容符号带「+」）；额定电压默认 16 V（可改，须为正值），端电压超过它（或极性电容反接超 1 V）会冒蘑菇云并写日志；电感以支路电流为未知量 |
| 二极管 D / 稳压管 DZ / LED | PN 结指数模型（N=1.752），正向压降可调；稳压管反向在 Vz 处击穿；LED 按正向电流点亮 |
| 三极管 Q（NPN / PNP） | Ebers-Moll，参数 β |
| MOS 管 M（N / P） | 开关模型，参数 Vth、Rds(on) |
| IGBT | Level-1 平方律，参数 Vth、K；输出侧另带导通压降 Vf |
| 运放 U | 开环增益、输出上下限、增益带宽积、压摆率、输入失调、偏置电流、输入 / 输出电阻；可引出 V+ / V− 电源引脚，此时摆幅跟着实际电源轨走 |
| 光耦 OC | 输入侧 LED + 输出侧光敏三极管（默认按 LTV-817），参数 Vf / CTR / Vce(sat) |
| TL431 VR | 三端可调基准，REF 超过基准电压即吸电流，Vka 稳定在设定值 |
| 变压器 T | 单绕组或「初级 + 辅助 + 次级」，参数为初级电感、匝数比、同名端 |
| OB2362 U | 昂宝电流模式 PWM 控制器（SOT23-6）行为级模型：65 kHz 振荡器、逐周期限流、VCC 欠压关断 |
| 逻辑门 | 与 / 或 / 非 / 异或 / 同或；输入高阻，输出按「电平 + 100 Ω 内阻」等效，可直接驱动 LED / MOS / 三极管 |
| **受控源** | **VCVS / VCCS / CCVS / CCCS**（图上显示 SRC1、SRC2…）。四端器件：右边一对是输出，左边一对是控制端 —— 电压控制型量的是控制端的电压差，电流控制型量的是**流经控制端**的电流（相当于自带一个 0 V 取样源）。增益在属性面板里填，量纲随类型变化（V/V、A/V、V/A、A/A） |
| 电压源 / 电流源 / 信号发生器 | 电压源、电流源在元件库里各有直流 / 交流（正弦）/ 脉冲三条；信号发生器支持正弦、方波（占空比可调）、三角波、锯齿波、SPWM（可设调制频率、载波频率与调制指数） |
| 开关 S / 按钮 SB | 默认闭合 1 mΩ、断开 1 GΩ，属性面板可分别设置导通 / 断开电阻；按钮按住才动作、松手复位（常开 / 常闭可选），仿真中点开关即通断 |
| 单刀双掷 / 双刀双掷开关 S | 单刀双掷 3 脚（COM、1、2），双刀双掷 6 脚（两组联动）；属性面板勾选「开关处于位置 1」或在仿真中点击切换第 1 / 2 掷，导通 / 断开电阻可设（默认 1 mΩ / 1 GΩ） |
| 接地 GND | 一个元件、五种符号：GND / AGND / DGND / PGND / EARTH。同种地并成一个网络，非主地经 1 MΩ 漏电阻接主地 |
| 电压测试点 TP / 差分测试点 DP | 单端探针测对地电压；DP 是两端探针，测两个引脚之间的电压（可跨在电阻、CE 或整段支路上），高阻不影响电路 |
| 电流测试点 IP | 串入 0 V 源的二端探针，读该支路电流 |
| 测量探针 MP | 放在导线上显示读数框：电压与电流的峰峰值 / 有效值 / 直流，能估出周期时再补频率 |
| 网络标签 NET | 单引脚，同名标签在网表里并成一个网络，不用拉线 |
| 万用表 XMM | 五档位：直流电压（10 MΩ 并联）、直流电流（串联）、电阻（注入 1 A）、交流电压 / 交流电流（按设定频率的一个周期算有效值） |

参考节点按 **GND → 任意一种地 → 万用表负端** 的顺序自动选取，三者都没有时会
提示无法确定参考节点。有万用表时可以连地都省掉（此时波形监控不可用，只能看读数）。

## 文件与数据

- **`.csm`**：JSON 格式，可读、可扩展。除了元件与导线，还记着纸张、分析参数、
  标注、字体颜色等；老版本文件缺字段时按默认值补齐，认不出的型号会跳过并给警告
  （不会静悄悄变成 0 Ω 电阻）。
- **多标签页**：一个标签一份电路，各自的画布、撤销历史与分析参数互不干扰。
- **单实例**：再次双击 `.csm` 不会开第二个窗口，而是在已有窗口里开新标签。
- **自动保存**：把未保存的改动直接写回 `.csm`（默认 10 分钟，可设 1–120）。
- **崩溃恢复**：按自己的间隔（默认 2 分钟）把「改过但没保存」的图纸另存副本，
  下次启动列出这些副本并询问是否恢复；手动保存或正常退出时清空。

## 外观与语言

- **主题**：「视图 → 主题」可选跟随系统 / 浅色 / 深色，画布、符号、图表与对话框
  都有各自的深色配色，切换立即生效（不用重启）。
- **语言**：界面文案在源码里一律写英文（`CSM_TR("Open File")`），各语言放在
  `resources/translations/circuit-master_<语言>.ts`，编译时用 lrelease 生成 `.qm`，
  随包放进 `translations/` 目录（不编进二进制，可替换或补语言）。

## 检查更新

- 菜单「帮助 → 检查更新…」手动检查，或启动 3 秒后自动检查一次（只在新版本出现时弹窗）。
- 数据来自随 Release 上传的 `latest.json`，按实测速度依次尝试几个镜像，某条卡住
  就并行补发；下载时显示当前地址与实时速度，装完自动收尾。
- 下载的安装包按清单里的 SHA-256 校验，不符即拒绝安装。
- 环境变量 `CSM_NO_UPDATE_CHECK=1` 可关闭启动检查。

## 项目结构

```
├── CMakeLists.txt
├── resources/
│   ├── assets/         qrc 清单、图标（SVG）与内置更新日志
│   ├── examples/       9 个内置示例电路
│   ├── translations/   中文 .ts
│   ├── linux/          .desktop 模板
│   ├── mac/            .icns
│   └── win/            .rc.in（图标 + 版本信息）、Inno Setup 脚本、中文语言包
├── scripts/            更新日志检查、翻译更新、打包脚本
├── src/
│   ├── core/           元件定义、电路文档、网表、单位、自动保存、更新检查
│   ├── sim/            稠密矩阵与 MNA 求解器
│   ├── ui/             原理图编辑器、波形、对话框
│   └── main.cpp
├── tests/              14 个测试二进制，一个文件一个
├── docs/               架构说明、贡献指南、截图
└── debian/             Debian 打包
```

## 实现要点

- **求解器**：未知量为非地节点电压 + 电压源 / 电感 / 受控电压源的支路电流；
  每个节点对地加 1 pS 的 gmin，避免浮空节点让矩阵奇异。
- **非线性**：二极管用牛顿迭代线性化，并采用 SPICE 的 pnjlim 限制每次迭代的
  电压跳变；三极管、MOS、运放同理。
- **瞬态**：电容伴随电导 `C/h` 与历史电流源，电感伴随电阻 `L/h` 与历史电压源，
  以后向欧拉积分，直流工作点作初始条件。
- **傅里叶**：对瞬态采样按段去直流、加窗后做基 2 FFT（补零到 2 的幂），
  输出单边幅值谱；窗可选矩形 / Hann / Hamming / Blackman，段数大于 1 时做分段平均。
  频率轴是线性的，最高到 Nyquist，幅值用 dB 表示。
- **连接关系**：所有引脚与导线顶点映射到 10 px 网格后并查集合并；十字交叉不算
  连接（右键「在此处打交点」才会连上）。
- **刚体变换**：多选旋转以精确的外框中心为轴、过程中不做吸附，转多少次都不会
  让连线和元件错开，连转四次正好回到原位。

公式与矩阵结构见 [docs/architecture.md](docs/architecture.md)。

## 构建、打包与发布

### 持续集成

| 工作流 | 触发 | 内容 |
| --- | --- | --- |
| `build-and-test.yaml` | push / PR | Linux（Ubuntu）、macOS（Homebrew Qt）、Windows（MSYS2 UCRT64）三平台编译 + 跑 `ctest`（校验 Qt ≥ 6.4 与产物；失败时自动 `--rerun-failed -V`） |
| `release.yaml` | 任意分支 / tag | Linux 四架构（amd64 / arm64 / loong64 / riscv64）`.deb` + 便携 tar.gz；Windows 两架构便携 zip 与 Inno 安装包；macOS 两架构 `.dmg`；然后生成校验和并发布 |

loong64 / riscv64 在 QEMU 下构建，跑 ctest 太慢，打包时跳过测试；测试由 amd64 /
arm64 的原生构建与 CI 的 ctest 作业覆盖。

### 本地打包

```bash
# Debian / Ubuntu：产物在上一级目录
dpkg-buildpackage -us -uc -b

# 从 .deb 生成便携 tar.gz
scripts/package-linux-tarball.sh --arch amd64 --from-deb ../circuit-master_1.0.0_amd64.deb
```

### 发版

版本号只有一个来源：仓库根目录的 `VERSION`（写法与 tag 一致）。CMake 在配置阶段
读它，生成 `csm_version.h` 供程序使用；`debian/changelog` 的版本必须与之一致，
否则配置阶段直接报错。

```bash
echo "v1.0.0" > VERSION
dch -v 1.0.0                                  # 同步 debian/changelog
# 在 CHANGELOG.md / CHANGELOG.en.md 写一节 "## [v1.0.0]"，Release 正文取这一节
git tag v1.0.0 && git push origin v1.0.0      # 打 tag 触发发布
```

未打 tag 的推送会生成 `continuous_build` 预发布，方便随时下载最新构建。

### 元件库 .csmmodel

元件库面板底部的「打开 / 保存」按钮可以导入 / 导出自定义元件。一个 `.csmmodel` 文件
就是一个元件：文件主体是 JSON 结构，另可带 `solver` 模型文本；导入时可以一次选多个文件，导出时把每个自定义元件写成一个文件。
也兼容旧的 `components` 数组格式。文件结构：

```json
{
  "format": "circuit-master-component",
  "version": 1,
  "id": "my_sensor",
  "name": "My Sensor",
  "category": "Custom",
  "prefix": "S",
  "model": "resistor",
  "defaultValue": 1000,
  "pins": [
    {"x": -30, "y": 0},
    {"x": 30, "y": 0}
  ],
  "symbol": [
    {"type": "rect", "x": -20, "y": -12, "w": 40, "h": 24},
    {"type": "text", "x": 0, "y": 0, "text": "SENSOR"}
  ]
}
```

- `model` 是自定义元件使用的仿真模型名（`resistor`、`capacitor`、`inductor`、
  `diode`、`voltage_source` 等）；自定义元件描述符号、引脚和默认参数，`pins`
  数量必须和该模型的引脚数一致。
- `symbol` 支持 `line`、`polyline`、`polygon`、`path`（M / L / Q / C / Z）、`arc`、
  `rect`、`circle`、`ellipse`、`text` 图元；可用 `filled`、`fill: "symbolFill"`、
  `fill: "ledGlow"` 和 `penWidth` 控制填充与线宽，`dash: true` 画虚线。
- `rect` 可用 `radius` 画圆角；`text` 支持 `w` / `h`、`align`（left / center / right）、
  `valign`（top / vcenter / bottom）、`fontSize`、`bold`、`counterRotate`、
  `variable: "multimeterModeLetter"` 和 `shrinkForLongText`。
- `properties` 可覆盖模型参数，例如 `value`、`vth`、`rdsOn`、`vf`。
- 导入的文件会记在设置里，下次启动自动加载；导出会为当前导入的每个自定义元件
  写一个 `<id>.csmmodel`。
- 内置元件放在 `resources/libraries/`，每个元件一个 `.csmmodel`；元件库里全部
  43 个内置元件的符号、引脚和属性都已经写在各自的文件里。线性元件（电阻、电容、
  电感、独立源、开关）的求解器模型写在文件的 `solver` 文本中；非线性器件、运放、
  变压器等仍由 C++ 模型处理，后续阶段继续迁移。
- 带变体的元件用 `"symbols": [...]` 描述多个符号，例如开关的 `closed`、运放的
  `opampPowerPins`、变压器的 `transformerKind` / `secondaryInverted`。
- 每个元件 `.csmmodel` 的 `type` 就是 `.csm` 里保存的型号标签（如 `R`、`C`、`U`）；
  接地和网络标签不在元件库文件里，它们的 `GND` / `NET` 标签仍由 C++ 提供。
- `name` 同时用作元件库名称、属性面板标题和报错信息里的显示名；同一型号有多个
  变体时（如直流 / 交流电压源、五种逻辑门），每个 `.csmmodel` 的 `name` 就是该变体的名称。
- `prefix` 是位号前缀（如 `R`、`C`、`U`），放在 `type` 后面。
- `unit` 是数值标签使用的单位（如 `Ω`、`F`、`H`、`V`、`A`、`V/V`）。
- `label` 可选，用来配置元件旋转后的标签位置：`top` / `bottom` 是水平放置时
  位号和数值的上下位置，`verticalLeft` / `verticalRight` 是竖放时两侧让开的距离。
- `saveFields` 是保存到 `.csm` 的字段列表；字符串直接写字段名，对象可用 `when`
  / `whenNot` 条件，例如变压器只在双绕组时保存 `auxRatio`。
- `fields` 定义属性面板动态生成的字段：`key`、`label`、`type`（`number` / `string` /
  `bool` / `enum`）、`target`（写入的 Component 属性名）、`unit`、`format`、`scale`、
  `options`、`when` / `whenNot`，以及 `min` / `max` / `minExclusive` / `lessThan` /
  `greaterThan` / `clamp` 等校验条件。
- `display` 定义画在原理图上的数值文本，由 `parts` 数组组成：`text` 是固定文字，
  `value` 是数值字段；数值片段可配置 `unit`（`component` / `none` / 单位字符串）、
  `format`（`eng` / `number` / `percent`）、`precision` 和 `scale`。
- `Component` 不再列出模型参数表：数值、布尔、枚举、字符串参数分别存在 `QHash`
  属性包里，通过 `number("value")`、`flag("closed")`、`integer("waveform")`、
  `text("refdes")`、`enumRef<Waveform>("waveform")` 这类通用访问器读写；属性面板
  按 `.csmmodel` 的 `fields` 动态创建字段，默认值由 `.csmmodel` 的 `properties` 提供。
- 内置元件的 `defaultValue` / `properties` 会用于新放置元件的初始参数，例如电阻
  的默认阻值、MOSFET 的 `vth` / `rdsOn`、IGBT 的 `vth` / `k` / `vf` 等。
- `solverModel` 指定 `solver` 文本里的模型名；`solver` 使用 `.csmmodel` 表达式语言，
  支持 `dc` / `transient` / `ac` 三个块，以及 `conductance`、`current`、`branch`、
  `open` 语句；交流表达式用 `|` 分隔实部和虚部。

## 开发约定

- 界面文案写英文，中文进 `.ts`；改完跑 `python3 scripts/update-translations.py`，
  `--check` 只查漏翻。
- 更新日志是写给**用户**看的：只写用户能感知到的变化，每条用粗体小标题开头
  （`- **多语言**：……`），不写内部实现（重构、测试拆分、构建参数、二进制体积等 ——
  那些写进提交信息）。中英两份，**新改动一律写在
  `## [未发布]` 下**，已发版段落不再改动。这一条容易出错，所以做成了检查：
  `python3 scripts/check-changelog.py`（或 `cmake --build build --target check_changelog`）。
- 提交信息遵循 [Conventional Commits](https://www.conventionalcommits.org/zh-hans/)，
  格式 `<type>(<scope>): <subject>`，详见 [docs/CONTRIBUTING.md](docs/CONTRIBUTING.md)；
  执行一次 `git config commit.template .gitmessage` 可启用提交模板。
- 新增元件需要同时补：符号绘制、求解器装配、属性面板与测试。

## 已知限制与路线图

当前版本 **1.0.0**。已知限制：

- 导线中间拐点不能单独拖动（只能拖首尾端点，或拖动导线主体让它变形）
- 二极管模型不含串联电阻与结电容；开关是理想电阻模型
- 瞬态为固定步长后向欧拉（一阶精度），暂不支持自适应步长与梯形法
- 稠密矩阵求解，建议元件规模在数百以内
- 交流分析只画幅值，暂未绘制相位曲线
- 傅里叶分析的分段平均不重叠，暂不支持设置重叠率与相位谱

计划：

- [x] 图纸标注（文本框、矩形框、直线、圆形，可调样式）
- [x] 受控源（VCVS / VCCS / CCVS / CCCS，四端、增益可调）
- [x] 对齐与分布、页面设置、打印与 PDF、自动保存与崩溃恢复
- [x] 运放饱和 / 带宽 / 压摆率 / 失调 / 偏置电流 / 输入输出电阻、可选电源引脚
- [ ] 导线拐点拖动、自动布线
- [ ] IGBT 开关特性、运放共模输入范围
- [ ] 自适应步长瞬态、梯形法、SPICE `.model` 导入
- [ ] 交流相位、阻抗与参数扫描
- [ ] 子电路与层次化设计、BOM

## 许可

以 **GNU 通用公共许可证第 3 版或更高版本（GPL-3.0-or-later）** 发布，全文见
[LICENSE](LICENSE)。

```
Copyright (C) 2026 Circuit Master Maintainers

This program is free software: you can redistribute it and/or modify it
under the terms of the GNU General Public License as published by the
Free Software Foundation, either version 3 of the License, or (at your
option) any later version.
```

可以自由使用、修改、再分发（含商用），但分发（含修改版）时必须同样以 GPL 提供源码，
且不提供任何担保。项目动态链接 Qt 6（LGPL-3 / GPL-3 双许可），GPL-3.0-or-later
对整个程序是自洽的；若打算改为 MIT / Apache 之类的宽松许可，需要另行满足 LGPL
对动态链接的全部要求。

Multisim、NI 等名称归其各自所有者；示例电路与截图均为本项目原创。
