# Contact Manager 通讯录管理系统

**Contact Manager** 是一个使用 C++23 编写、面向 Windows 终端的全屏交互式（TUI）通讯录管理程序。它最多可管理 1,000 条联系人记录，对每个字段进行校验，使用 CSV 文本文件持久化数据，并通过原子写穿式快照（atomic write-through snapshot）与启动恢复机制防止数据丢失。

[English](README.md) | 中文

## 项目概述

本项目实现 C++ 程序设计大作业的题目一「通讯录」。程序没有采用传统的数字菜单，而是提供了一个键盘驱动的全屏终端界面，具备严格分页、前缀搜索、就地编辑、中文/UTF-8 输入支持以及即时校验反馈。

## 主要特性

- **全屏 TUI**：使用 ANSI 转义序列、备用屏幕缓冲区、光标隐藏/恢复、彩色高亮与提示，以及无效操作时的终端响铃。
- **完整的增删改查流程**：浏览联系人列表、查看完整详情、插入、编辑，以及带二次确认的删除。
- **严格分页**：每页显示 10 条联系人，光标不会自动跨页；使用 `PageUp`/`PageDown` 或分页栏翻页时保持行偏移。
- **前缀搜索/筛选**：在列表页可直接按**编号**、**姓名**或**电话**筛选；筛选内容为空时显示全部联系人。
- **就地编辑**：直接在原行编辑字段；通过 Windows 宽字符控制台 API 接收中文输入，避免中文损坏。
- **校验与反馈**：必填项、重名、容量上限、电话/邮箱格式、CSV 分隔符冲突等都会检查；所有检测到的错误会一次性列出，出错行以红色高亮，提示时伴随终端响铃。
- **CSV 持久化**：联系人保存在 `contacts.csv` 中，每条记录一行、逗号分隔、可直接阅读。
- **原子化崩溃恢复**：每次数据变更先把完整列表写入暂存文件 `contacts.csv.tmp.new`，再原子替换 `contacts.csv.tmp`；写入失败会回滚内存中的修改。下次启动若发现可用快照，会询问用户采纳或丢弃；损坏的快照会被自动忽略；若数据库无法安全加载，则禁用本次会话的保存。
- **日志**：带时间戳的 DEBUG/INFO/WARN/ERROR 日志写入 `debug.log`（每次启动时截断重写）。
- **Unicode 感知且防注入的显示**：按 Unicode 显示宽度计算列宽，中文字符在表格中对齐正常；来自用户的文本在显示前会移除控制字符并转义样式标记。
- **Doxygen 文档**：源码包含 Doxygen 注释，可生成 HTML/LaTeX 文档。

## 页面与操作说明

程序包含三个页面；插入页在编辑已有联系人时会复用为**编辑模式**（Edit）。

| 页面 | 用途 |
|------|------|
| **列表页（List）** | 分页联系人表格、搜索/筛选栏、新增/退出操作 |
| **详情页（Detail）** | 只读展示全部字段，提供编辑 / 删除 / 返回操作 |
| **插入/编辑页（Insert / Edit）** | 新建联系人或修改已有联系人的表单 |

页面流转概览（对应的 Mermaid 图见 [`docs/page-navigation.mmd`](docs/page-navigation.mmd)）：

- `列表` → 选中某行 → `详情` → 编辑 → `插入页（编辑模式）` → 保存 → `详情`
- `列表` → 选中某行 → `详情` → 删除 → 确认 → `列表`
- `列表` → `+` → `插入页` → 保存 → `列表`
- `插入页` / `编辑页` → `Esc` 或 `Cancel` → 返回 `列表` / `详情`
- `列表` → `Esc` → 退出程序（正常退出时保存数据）

### 列表页（List）

| 按键 | 作用 |
|------|------|
| `Up` / `Down` | 在当前页内移动焦点：联系人行 → 分页栏 → 搜索栏（反向同理）；**不会**自动跨页 |
| `PageUp` / `PageDown` | 上一页 / 下一页；焦点在联系人行时保持页内行偏移，焦点在分页栏或搜索栏时保持在原位 |
| `Home` / `End` | 跳到第一条 / 最后一条联系人 |
| `Left` / `Right`（焦点在分页栏） | 上一页 / 下一页（已在首页/末页时响铃） |
| `Left` / `Right`（焦点在搜索栏） | 在**编号** ↔ **姓名** ↔ **电话**之间切换搜索字段（默认停在**姓名**；到达两端后停止，不循环） |
| `Enter`（焦点在联系人行） | 进入该联系人的详情页 |
| `Enter`（焦点在搜索栏） | 编辑筛选文本（`Esc` 或 `Ctrl+C` 取消并保留当前筛选） |
| `+` | 进入插入页（联系人已满时拒绝并显示提示） |
| `Esc` | 退出程序（正常退出会保存 `contacts.csv`） |

筛选匹配规则：

- **姓名**：前缀匹配（`starts_with`）。
- **电话**：前缀匹配。
- **编号**：数字前缀匹配（例如筛选 `1` 会匹配编号 1、10–19、100–199 等）；非数字的编号筛选不会匹配任何记录。
- 筛选为空时显示全部联系人；提交新筛选后焦点重置到首行、第一页。
- 筛选文本在各搜索字段之间共用：切换字段会立即重新计算匹配结果，但不会清空筛选文本。
- 页面标题显示存储的联系人总数；列表表格显示**编号、姓名、电话、分组**四列，详情页显示全部字段。
- 列表为空或无匹配结果时，表格内部会显示对应提示语。

### 详情页（Detail）

| 按键 | 作用 |
|------|------|
| `Left` / `Right` | 在 **Edit**、**Delete**、**Back** 之间循环切换焦点（默认停在 **Back**） |
| `Enter` | 执行当前获得焦点的操作 |
| `Esc` | 返回列表页 |

细节说明：

- 显示只读的 **ID** 与全部六个存储字段；可选字段为空时显示 `(empty)`。
- 超过 100 个显示列的值会在视图中被截断；用户文本经过净化处理，不能注入终端转义序列或样式标记。
- 删除时会弹出确认对话框，显示联系人姓名（截断至 48 列）与编号，默认选中较安全的 **Cancel**：

  | 按键 | 作用 |
  |------|------|
  | `Left` / `Right` | 在 **Delete** 与 **Cancel** 之间切换 |
  | `Enter` | 确认当前选择 |
  | `Esc` | 取消，保持数据不变 |

- 若删除失败，页面会区分「联系人不存在」与「快照写入失败」两种情况给出提示。

### 插入/编辑页（Insert / Edit）

| 按键 | 作用 |
|------|------|
| `Up` / `Down` | 在字段与底部操作按钮之间移动（插入模式初始焦点在只读的 ID 行；编辑模式初始焦点在 **Name**） |
| `Enter`（焦点在字段上） | 就地编辑该字段；在只读 ID 行按 `Enter` 只会响铃 |
| `Enter`（焦点在操作栏） | 执行 **Insert**（编辑模式下为 **Save**）/ **Cancel** |
| `Left` / `Right`（焦点在操作栏） | 在确认按钮与取消按钮之间切换 |
| `Esc` | 取消并返回（新建模式返回列表页，编辑模式返回详情页） |

字段编辑行为：

- 可以输入可打印字符（包括中文）；`Backspace` 删除最后一个字符。
- `Enter` 提交字段；`Esc` 或 `Ctrl+C` 取消编辑且不修改字段内容。
- 在可选字段（`Email`、`Address`、`Note`）提交空行会清空该字段；在必填字段提交空行会保留原值。
- 提交一个字段后焦点自动跳到下一个字段（最后一个字段除外）。
- 编辑行中用户文本的控制字符会被过滤，存储文本在渲染前会转义标记，因此输入 `<32>` 或 `</>` 会按字面显示，而不会改变颜色。
- **ID** 行只读：新建模式显示 `(auto-generated)` 并由程序自动分配；编辑模式显示 4 位补零的固定编号。
- 点击 **Insert**/**Save** 时执行全部校验，并逐项列出所有错误（适用时标注所属字段）；出错行以红色高亮（未选中时显示 `!`）并显示红色数值，同时保留草稿以便修改。
- 校验成功则带绿色提示返回列表页或详情页；取消则带黄色提示返回。

## 数据模型与校验规则

每条记录是一个 `Contact`，包含六个存储字段；只读的编号通过 `DisplayContact` 与 `Contact` 一起传递。

| 字段 | 是否存入 CSV | 规则 |
|------|:------------:|------|
| `id` | 否 | 联系人在列表中的 1 起始位置编号，界面显示为 4 位补零（`0001`–`1000`）。天然唯一，不持久化；删除某条记录后，后续记录的编号会前移。 |
| `name` | 是 | 必填（去除首尾空白后非空），在所有联系人中必须唯一，不得包含 `,`。 |
| `phone` | 是 | 必填（去除首尾空白后非空），必须是 11 位中国大陆手机号：以 `1` 开头，第二位为 `3`–`9`，其余均为数字；不得包含 `,`。 |
| `group` | 是 | 必填（去除首尾空白后非空），不得包含 `,`。 |
| `email` | 是 | 可选；若非空（去除首尾空白后），须匹配 `^[A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,}$`；不得包含 `,`。 |
| `address` | 是 | 可选，不得包含 `,`。 |
| `note` | 是 | 可选，不得包含 `,`。 |

其他约束：

- **容量**：最多 `1,000` 条联系人（`Constants::ValidContactSize`）。达到上限后列表页拒绝进入插入页，`ContactManager` 也会拒绝添加。
- **姓名唯一**：通过 `std::unordered_set` 维护姓名集合进行重复检查。
- **分隔符限制**：CSV 不支持引号或转义，因此所有字段都禁止包含逗号。
- **长度限制**：任务书建议的字段长度上限（20/50/100 字符）未在校验中强制；超长值只在显示时截断（列表单元格按列宽截断，详情页截断至 100 列）。
- **错误处理**：`Contact::validate()`、`addContact()` 与 `updateContact()` 返回 `std::expected<T, std::vector<ContactError>>`，可一次性报告多个校验错误；`deleteContact()` 与 `getContactVerbose()` 返回 `std::expected<T, ContactError>`。若快照写入失败，修改会被回滚并返回 `ContactError::PersistenceFailed`。界面将错误码映射为可读的提示信息。

## 文件格式、持久化与恢复机制

程序在**当前工作目录**下使用以下文件：

- `contacts.csv`：正式提交的联系人数据库。
- `contacts.csv.tmp`：每次数据变更时写入的恢复快照。
- `contacts.csv.tmp.new`：用于原子替换 `contacts.csv.tmp` 的临时暂存文件（瞬间存在）。
- `debug.log`：运行日志，每次启动时截断重写。

### CSV 格式

每条联系人占一行，无表头，保存时固定为六个逗号分隔字段：

```text
name,phone,group,email,address,note
```

可选字段留空，例如：

```text
Alice,13800138000,Friends,alice@example.com,Beijing,Met at university
Bob,13900139000,Family,,,
```

- 加载时一条记录允许包含 3 至 6 个逗号分隔字段；省略的末尾可选字段视为空。少于 3 个或多于 6 个字段视为格式错误。
- 加载时会去除字段首尾空白（空格、制表符、`\r`）。
- 跳过空行。
- 加载时若遇到格式错误的记录（字段数量不对、字段非法等），会跳过该行并记录警告日志；重名记录同样会被跳过并记录日志。
- 字段值中不允许出现逗号，不支持引号转义。
- 若 `contacts.csv` 不存在，则以空列表启动（正常退出时会创建一个空文件）。
- 若 `contacts.csv` 无法打开或读取失败，或者文件包含记录但没有任何一条有效记录，则本次会话禁用持久化（修改操作返回 `PersistenceFailed`，退出时不会覆盖数据库）。

### 原子化防崩溃持久化流程

1. **原子写穿快照**：每次成功的添加、更新或删除操作后，把当前完整列表写入 `contacts.csv.tmp.new`，刷新并关闭后再重命名覆盖 `contacts.csv.tmp`。若打开、写入或重命名失败，内存中的修改会被回滚，界面报告保存失败。
2. **正常退出**：`ContactManager` 析构时写入最终快照，并将 `contacts.csv.tmp` 重命名覆盖 `contacts.csv`，不留下 `.tmp` 文件。
3. **异常退出**：若进程在正常关闭前被终止（例如直接关闭控制台窗口、在非字段编辑状态下按下 `Ctrl+C`、崩溃或断电），`contacts.csv.tmp` 会残留。
4. **下次启动**：程序检测到残留快照并校验其可用性：
   - 不可用的快照（空文件、无法读取、包含格式错误的记录或没有任何有效记录）会被自动忽略并删除，同时记录警告日志；随后正常加载 `contacts.csv`。
   - 可用的快照会显示恢复对话框：
     - **Adopt**（默认）：加载恢复快照；
     - **Discard**：删除 `contacts.csv.tmp` 并加载 `contacts.csv`；
     - `Left`/`Right` 切换选项，`Enter` 确认，`Esc` 丢弃快照。
5. **加载保护**：程序会记录本次加载是否安全。若数据库无法打开、读取出错，或文件有记录但一条都未成功加载，则本次会话禁用保存，避免覆盖原有数据库。

### 日志

`debug.log` 在程序启动时通过 `freopen("debug.log", "w", stderr)` 打开，因此每次启动都会截断重写。日志格式为 `YYYY-MM-DD HH:MM:SS [LEVEL] message`（UTC+8），级别包括 `DEBUG`、`INFO`、`WARN`、`ERROR`。Debug 构建定义 `DEBUG_MODE`，记录 `DEBUG` 及以上级别；其他构建从 `INFO` 级别开始记录。日志内容涵盖启动/恢复决策、被跳过的记录、页面导航、校验失败与持久化错误。

## 作业要求对应情况

| 任务书要求 | 实现方式 |
|------------|----------|
| 联系人数据定义 | `struct Contact`（姓名、电话、分组、邮箱、地址、备注）+ `struct DisplayContact`（编号 + 联系人） |
| 技术路线 | 数据使用 `struct Contact`，管理使用 `class ContactManager` 封装私有数据和成员函数 |
| 数组管理不超过 1000 条、编号唯一、不越界 | `std::vector<Contact>` + 容量检查（`ValidContactSize = 1'000`）；编号为 1 起始的位置索引，天然唯一；`addContact(contact, insertAt)` 支持在指定位置插入并后移后续元素，界面默认追加到末尾；删除后后续元素前移 |
| 创建与初始化、从文本文件读取 | 启动时加载 `contacts.csv`；文件不存在时以空表启动；非法行跳过并记日志；无法安全加载时禁用保存 |
| 添加联系人 | 插入页；重名、必填项为空、容量已满、格式非法都会拒绝并显示提示，且一次性列出所有错误 |
| 删除联系人 | 详情页 Delete 操作 + 二次确认对话框（默认 Cancel）；`ContactManager` 提供按编号和按姓名删除的重载；标题中的人数自动更新 |
| 更新维护 | 编辑模式复用插入页；保持编号不变；改名时检查重名；所有字段均可编辑 |
| 查询与显示 | 列表页表格 + 严格每页 10 条分页；支持按编号/姓名/电话前缀筛选；详情页显示全部字段；空结果有提示 |
| 保存与读取 | `contacts.csv` 逗号分隔字段；跳过空行；非法行记日志；退出自动保存；原子写穿 `.tmp` 快照实现崩溃恢复 |
| 菜单与输入校验 | 全屏键盘 TUI 替代数字菜单（任务书允许 GUI/TUI）；所有输入均校验，错误时显示提示并响铃 |
| 选做扩展 | CSV 存储、带时间戳的操作日志（`debug.log`）、崩溃恢复、Unicode/中文感知界面、Doxygen 文档 |

与任务书原始建议的差异说明：

- 界面为全屏 TUI 与方向键交互，而非数字菜单。
- 数据文件名为 `contacts.csv`，采用逗号分隔的六个字段（`name,phone,group,email,address,note`），而非任务书示例的 `contacts.txt` + `|` 分隔；格式已在上文写清。
- `id` 是位置索引，不存入文件；删除前面的联系人会导致后续联系人重新编号。
- 电话校验比任务书的「数字、连字符、空格」更严格：只接受 11 位中国大陆手机号。
- 查询采用前缀匹配；任意子串搜索、排序、批量删除以及独立的分组统计视图尚未实现。
- 任务书建议的字段长度上限（20/50/100 字符）未在校验中强制；列表单元格按列宽截断超长内容显示，详情页截断至 100 列。
- `ContactManager::addContact` 支持指定位置的 `insertAt` 参数，但插入页始终把新联系人追加到末尾。

## 架构与项目结构

```text
main.cpp                     程序入口：设置控制台 UTF-8 代码页、将 stderr 重定向到 debug.log、启动 Displayer
src/
  contact-manager.hpp/.cpp   增删改查、前缀查询、容量/唯一性检查、原子快照与恢复
  displayer.hpp/.cpp         页面状态机、导航分发，持有 Terminal 与 ContactManager
  terminal.hpp/.cpp          ANSI 屏幕控制、SGR 标记渲染、按键读取、UTF-8/中文行内编辑
  common/
    contact.hpp/.cpp         Contact/DisplayContact、ContactError、校验与 CSV 记录转换
    logger.hpp               单例时间戳日志器（stderr -> debug.log）
  pages/
    ipage.hpp                IPage 接口：render / handleInput / onEnter
    navigation.hpp           NavRequest 页面跳转描述
    list.hpp/.cpp            列表页：分页、搜索栏、新增/退出
    detail.hpp/.cpp          详情页：只读字段、编辑/删除/返回、删除确认对话框
    insert.hpp/.cpp          插入/编辑表单页与校验提示
  utils/
    constants.hpp            Email 正则、字段数量、容量、ANSI 转义码、菜单枚举
    dialogs.hpp              对话框边框模板与辅助函数
    functions.hpp            字符串 trim/split、电话校验、按钮样式
    keypress.hpp             Key 枚举
    text.hpp                 UTF-8 解码、显示宽度、截断、填充、控制字符过滤、标记转义
tests/
  test-utils.hpp             基于 constexpr 的相等断言辅助（尚未接入 CTest）
docs/
  page-navigation.mmd        Mermaid 页面导航图
  doxygen/                   生成的 Doxygen HTML/LaTeX 文档（已 git 忽略）
experiments/                 开发过程中的独立原型程序（不参与构建）
Doxyfile                     Doxygen 配置
CMakeLists.txt               CMake 构建配置
```

设计要点：

- **页面接口**：`Pages::IPage` 提供 `render()`、`handleInput()`、`onEnter()`。每个页面返回 `NavRequest` 描述下一个菜单、可选提示信息/颜色以及目标联系人编号；`Displayer` 统一负责唯一的页面切换循环。
- **延迟导航**：输入处理函数返回导航请求而不是直接切换页面，使渲染与导航逻辑解耦。
- **样式标记与安全显示**：`Terminal` 使用局部样式栈解析 `<参数>` SGR 标记与 `</>` 关闭标记，每次 `write()` 结束后都会强制重置样式；`<<` 会输出字面 `<`。不可信文本在显示前会经过 `Text::sanitizeForDisplay()`（去除 C0/DEL 控制字符，并把每个 `<` 转义为 `<<`），因此存储文本既不能注入 ANSI 序列，也不能开启/关闭样式。宽度辅助函数 `styledDisplayWidth()` 与 `padRightStyled()` 在计算对齐时会忽略 ANSI 与标记。
- **Unicode 排版与输入**：`Text::displayWidth()` / `truncateTo()` / `padRight()` 基于 UTF-8 码点计算终端列宽；`Terminal::readLine()` 通过 `ReadConsoleW` 以 `std::wstring` 编辑文本，避免中文输入损坏。若标准输入不是真实控制台（例如重定向或部分 IDE 运行控制台），会退回到 `std::getline(std::cin, …)`，行编辑能力有限。
- **错误类型**：使用 `std::expected` + `ContactError` 替代异常，让界面显式处理失败原因；校验错误可聚合返回多个，快照失败会回滚修改。
- **无外部运行时依赖**：只依赖 C++ 标准库和 Windows Console API。

## 环境要求与构建

### 前置要求

- **Windows**（终端层使用 `windows.h`、`conio.h` 和 Win32 Console API）。
- **C++23 编译器**；开发与测试使用 **MSYS2 UCRT64** 中的 GCC（`ucrt64/bin/g++`）。
- **CMake 3.20+**（`CXX_STANDARD 23` 需要该版本，`CMakeLists.txt` 也以此为最低要求）以及 **Ninja**（可选，测试环境使用）。
- `stdc++exp` 库（GCC/libstdc++ 的配套库；在本项目中提供 `std::print`/`std::println` 的终端后端实现，例如 `std::__open_terminal` 与 `std::__write_to_terminal`；`CMakeLists.txt` 已链接）。
- **真实 Windows 控制台**（Windows Terminal、conhost、PowerShell、CMD），建议窗口至少约 **120 列 × 30 行**：详情页边框宽 119 列，列表表格宽 82 列，插入/编辑页约 50 列。

### 构建与运行

在仓库根目录，使用 MSYS2 UCRT64（或兼容环境）终端执行：

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
.\build\contact_manager.exe
```

或者使用 CLion：打开仓库，选择 MSYS2 UCRT64 工具链，运行 `contact_manager` 目标即可。

注意事项：

- 项目启用了 `-Wall -Wextra -Werror`，警告即编译错误。
- `CMakeLists.txt` 当前使用 GCC 风格的编译选项并链接 `stdc++exp`，因此需使用 GCC 工具链（MSYS2 UCRT64）构建。
- `Debug` 构建会定义 `DEBUG_MODE` 并启用 `DEBUG` 级别日志。
- 数据文件（`contacts.csv`、`contacts.csv.tmp`、瞬时文件 `contacts.csv.tmp.new`）和 `debug.log` 会创建在启动可执行文件时所在的当前工作目录。
- 要获得完整的就地编辑体验（包括 `Esc`/`Ctrl+C` 取消与预填原值），请在真实 Windows 控制台中运行。若标准输入被重定向或通过管道输入，编辑会退回到 `std::getline`，部分能力（如 `Esc` 取消）不可用。
- 如果在 MSYS2 终端外直接运行 exe，需要确保所需的运行时 DLL 可被找到（例如将 `ucrt64/bin` 加入 `PATH`）。

### 测试

`tests/test-utils.hpp` 提供了轻量的 `constexpr` 断言辅助（`expectEqual`、`expectNotEqual`），用于将来基于宏/CTest 且不依赖外部库的测试套件。自动化测试与 CTest 目标目前尚未接入 `CMakeLists.txt`。

## 文档

- API 文档配置在 [`Doxyfile`](Doxyfile) 中。它会扫描 `main.cpp`、`src/`、`README.md` 和 `README_zh.md`，把 `README.md` 作为主页，并将 HTML/LaTeX 输出到 `docs/doxygen/`（已被 git 忽略）。在仓库根目录运行：

  ```powershell
  doxygen Doxyfile
  ```

  HTML 入口为 `docs/doxygen/html/index.html`。`Doxyfile` 已设置 `HAVE_DOT = YES`；若要生成类协作/继承关系图，需安装 Graphviz 并确保 `dot` 在 `PATH` 中（或配置 `DOT_PATH`）。
- [`docs/page-navigation.mmd`](docs/page-navigation.mmd) 是页面导航流程的 Mermaid 源码流程图，可使用支持 Mermaid 的查看器预览（Doxygen 不会渲染 Mermaid）。
