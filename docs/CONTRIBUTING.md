# 贡献指南

## 提交信息规范

本项目采用 [Conventional Commits 1.0.0](https://www.conventionalcommits.org/zh-hans/)。

```
<type>(<scope>): <subject>

<body>

<footer>
```

### type

| 类型 | 用途 |
| --- | --- |
| `feat` | 新功能 |
| `fix` | 修复缺陷 |
| `docs` | 文档变更 |
| `style` | 格式调整（不影响逻辑） |
| `refactor` | 重构（既不新增功能也不修缺陷） |
| `perf` | 性能优化 |
| `test` | 测试相关 |
| `build` | 构建系统或依赖变更 |
| `ci` | 持续集成配置 |
| `chore` | 杂项（版本号、脚手架等） |
| `revert` | 回滚提交 |

### scope（可选）

建议使用模块名：`core`、`sim`、`ui`、`docs`、`build`、`test`、`packaging`。

### 书写要求

- `subject` 使用祈使句、简洁明确，不超过 50 个字符，结尾不加句号
- `body` 说明**为什么**修改以及影响范围，可分行列举
- 破坏性变更在 type 后加 `!`，或在 footer 写 `BREAKING CHANGE: 说明`

### 示例

```
feat(sim): 支持自适应步长瞬态分析
fix(ui): 修复旋转后引脚标签与符号重叠
refactor(core): 用并查集替换网表连通性遍历
perf(ui): 仅在需要时重算节点编号
docs: 补充 MNA 装配公式与验证数据
test(core): 增加二极管整流基准用例
build: 将 Qt 最低版本提升到 6.5
chore(release): v0.2.0
```

破坏性变更：

```
feat(core)!: 重命名网表 API 为节点索引

BREAKING CHANGE: Netlist::nodeOf 参数由引脚指针改为 (componentId, pinIndex)。
```

## 开发流程

1. 从 `master` 创建分支，例如 `feat/adaptive-step`、`fix/wire-snap`
2. 修改后本地验证：

   ```bash
   cmake --build build -j"$(nproc)"
   ctest --test-dir build --output-on-failure
   ```

3. **提交前先格式化**（astyle，规则在 `scripts/code-format.cfg`）：

   ```bash
   cd scripts && python code-format.py
   ```

   它会重排 `src/` 与 `tests/` 下的 `.c/.cpp/.h`。格式化只动空白与换行，不改变逻辑；
   提交前跑一遍，别把格式改动混进功能提交里
4. 按上述规范提交，一个提交只做一件事
5. 合并前确保所有测试通过、无编译警告

## 更新日志

更新日志是写给**用户**看的，不是开发记录：

- 只写用户能感知到的变化 —— 新功能、行为变化、修好的问题
- 每条开头用粗体小标题：`- **多语言**：……`，一眼能扫出这一版改了什么
- 不要写内部实现 —— 重构、测试拆分、构建参数、文件名、二进制体积这类细节写进提交信息
- 中英两份（`CHANGELOG.md` / `CHANGELOG.en.md`）内容保持一致，新改动写在 `## [未发布]` 下
- 改完跑 `python3 scripts/check-changelog.py`（已发布的段落不许再动）

## 文档截图

`docs/screenshots` 里的图片都由 `scripts/update-docs-screenshots.py` 在 Qt 的
offscreen 平台上生成。截图工具的 C++ 源码也内嵌在这个脚本里，运行时先写到
`build/doc_screenshots.cpp`，再由 CMake 的 `doc_screenshots` 目标编译。改完界面后
不要手工截图覆盖，运行脚本重拍即可：

```bash
python3 scripts/update-docs-screenshots.py                 # 全部重拍
python3 scripts/update-docs-screenshots.py --only main,scope
cmake --build build --target update_docs_screenshots        # 等价于全部重拍
```

脚本会先生成并构建 `doc_screenshots`（按需生成翻译），再逐张写入
`docs/screenshots`。截图固定使用中文界面和浅色主题，不会改动本机的语言与主题
设置。新增截图时，在脚本的 `DOC_SCREENSHOTS_CPP` 里加一个渲染函数，并在
`SHOTS` 列表里登记即可。`build/doc_screenshots.cpp` 是生成产物，不要直接改。

## 代码风格

- C++17，4 空格缩进，类型使用 `PascalCase`，成员使用 `m_` 前缀
- 头文件使用 `#pragma once`
- 界面文本使用中文，注释解释“为什么”而非“是什么”
- 新增元件需同时补充：符号绘制（`Symbols.cpp`）、求解器装配（`SimulatorAssemble.cpp`）、属性面板与测试
