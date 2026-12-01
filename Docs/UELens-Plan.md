# UELens · 虚幻项目分析插件规划 v2

> 目标：把这次「手工读 4900 行代码 → 出 6 张图 + 69 条评审」产品化。
> 形态：**做成 DSH 插件**——在 DSH 里选一个 UE 工程文件夹，点「分析项目」，得到可交互架构图、流程图、模块结构图与问题清单。
> 原则：**事实由确定性解析器产出，图由模板合成，AI 只做解释与建议**。离线可用、结果可复现、每条结论都能点回源码行号。

> 本版基于实读结论：DSH 0.2.2-rc.1 支持 Host/Client 插件、目录选择器、子进程与全局面板；MVP 只需 Node ≥ 20，不需要安装 UE 引擎。技术事实与来源见 [Docs/PluginTechResearch.md](PluginTechResearch.md)。

---

## 0. 一句话定义

**UELens = UE 工程的「X 光机」，以 DSH 插件形态交付。**

用户在 DSH 里点一个按钮（或在对话里说一句「分析这个 UE 工程」），插件：

1. 弹出目录选择器，定位 .uproject；
2. 在子进程里静态解析 Source / Config / Content（不编译、不开编辑器）；
3. 生成 6 类图 + 问题清单 + 一份 HTML 报告；
4. 在侧边面板里直接看图，点节点跳源码；一键导出报告。

产物：
- 运行时架构图（谁拥有谁、谁订阅谁、哪里断了）
- 游戏状态机图（枚举 + SwitchState 调用点）
- 主交互/数据流程图（从输入回调查到副作用）
- 按模块拆分的结构树 ×N
- 类关系图（继承/实现/组合/依赖）
- 问题清单（P0/P1/P2，带 file:line 与修复建议）
- 可导出 HTML / Markdown / SVG

---

## 1. 产品形态：为什么是 DSH 插件

核实过 DSH 四类扩展形态后，结论是「DSH 插件」不是将就，而是**最贴合需求的形态**：

| 形态 | 能力 | 限制 | 结论 |
|---|---|---|---|
| **DSH Host 插件** | 注册工具、起子进程、读写文件（ctx.fs）、网络请求 | 无 UI 组件 | **要**（解析与产图） |
| **DSH Client 插件** | root 级 main slot 开全局面板、header 按钮、React 组件 | 不能 iframe 塞 HTML、不能接管 app root、样式只用 --dsw-alias-* token | **要**（面板与看图） |
| **DSH Skill** | SKILL.md 注入流程与知识 | 不执行代码 | **要**（随包提供，教 agent 怎么用） |
| DSH 目录选择器 | dsh-host-directory-picker，native/browse 两种后端 | 只服务 GUI 宿主 | **要**（选文件夹） |
| 独立桌面 App | 完全自主 UI、重前端、可离线分发 | 打包/签名/更新都要自己做 | 可选，后期 |
| UE 编辑器插件 | 引擎内反射/AssetRegistry 真值 | 绑引擎版本、要编译、只能分析已打开工程 | 只做深度模式入口 |

**推荐路线**：Host 插件（解析 + 图 + 规则）→ Client 面板（选目录、进度、看图、导出）→ Skill（教 agent 调用）→ 独立 CLI（深度模式/CI）→ 桌面 App（可选）。

> 关键判断：不要先做 UE 编辑器插件，也不要先做独立桌面 App。DSH 插件能复用宿主的目录选择、面板、审批、沙箱、更新机制，**2-3 周就能有可用版本**。

---

## 2. 用户流程

### 2.1 两个入口
- **面板入口**：DSH 侧边/全局面板「UE 项目分析」→ 点「选择工程」→ 目录选择器 → 点「开始分析」。
- **对话入口**：直接说「分析 E:\Project\UEProject\Exhibit」→ agent 调用 ue_scan_project 工具 → 生成报告 → 面板自动打开。

### 2.2 分析配置（默认全开，高级可关）
- **范围**：C++ 源码 / 配置 / 内容资产（只扫路径与包摘要）/ 插件
- **深度**：
  - 快速模式（默认）：纯 Node，不依赖引擎，10 万行 < 30s
  - 深度模式（可选）：检测本机 UE 引擎 → 调 UnrealEditor-Cmd + Python 导出 UClass/蓝图/AssetRegistry → 合并进事实层（分钟级）
- **产出图**：架构 / 状态机 / 流程 / 模块树 / 类图 / 依赖图（多选）
- **规则集**：内置规则 / 自定义规则包

### 2.3 分析中
分阶段真实进度（不是假进度）：扫描 → 解析（按文件数）→ 建图 → 生成图（逐张，失败重试）→ 规则汇总 → 报告。
解析在子进程跑（不卡 DSH 主进程）；可取消；单个文件失败不阻断（partial report）。

### 2.4 报告面板
~~~
┌──────────────────────────────────────────────────────────────┐
│ Exhibit · UE 5.7 · 76 files / 4906 lines    [重新分析] [导出] │
├──────────┬───────────────────────────────────────────────────┤
│ 概览      │  评分卡：分层 / 生命周期 / 内存 / 性能 / 扩展性 / 规范 │
│ 架构图    │  ─────────────────────────────────────────────     │
│ 状态机    │  图（SVG，可缩放/拖拽；点节点 → 右侧证据面板）        │
│ 流程图    │                                                    │
│ 模块树    │  右侧：节点说明、file:line、关联规则、置信度          │
│ 类图      │                                                    │
│ 问题清单  │                                                    │
│ 依赖矩阵  │                                                    │
└──────────┴───────────────────────────────────────────────────┘
~~~
- **图在面板里用内联 SVG 渲染**（复用 archify 的 JSON-IR → SVG 渲染器），**不要 iframe archify 页面**——拿不到主题 token / 明暗 / locale。
- 完整交互版 HTML 用系统浏览器打开（导出目录里的 index.html）。
- 点节点跳源码：VS Code / Rider / Explorer 定位（可配置协议）。
- 问题清单：按 P0/P1/P2 × 模块 × 规则筛选；展开「现象/为什么/怎么改/证据」。
- 导出：HTML 报告 / Markdown / SVG / PNG。

### 2.5 历史与增量
- 报告写到工程工作区（或用户指定目录）：UELens/<timestamp>/facts.json + diagrams/ + report.html。
- 增量：文件 mtime + sha1 缓存，只重解析变更文件与依赖闭包；二次分析 < 5s。

---

## 3. 系统架构（DSH 插件形态）

~~~
┌──────────────────────────── DSH Web GUI ─────────────────────────────┐
│  Client 插件（React bundle）                                          │
│   ├─ root main slot：UE 项目分析 全局面板（选目录 / 进度 / 看图 / 导出）│
│   ├─ header utilities：入口按钮                                       │
│   └─ settings.section：引擎路径、规则开关、AI 开关                     │
└───────────────────────────────┬──────────────────────────────────────┘
                                │ projection / remote 数据
┌───────────────────────────────▼──────────── DSH Host 进程 ───────────┐
│  Host 插件 @local/dsh-ue-arch（Node ESM）                             │
│   ├─ tools：ue_scan_project / ue_build_diagrams / ue_open_report     │
│   ├─ services：目录选择器、ctx.fs（沙箱）、ctx.subprocess、jobs        │
│   └─ 缓存：SQLite / JSON（增量）                                       │
└───────────────────────────────┬──────────────────────────────────────┘
                                │ spawn(node, [worker.mjs])，stdio 受控
┌───────────────────────────────▼──────────── 解析子进程 ──────────────┐
│  uelens-core（纯 Node，可独立成 CLI）                                  │
│   ProjectScanner → Parsers → FactGraph → Synthesizers → ReportBuilder │
│     .uproject       ConfigParser   types/edges   6 图模板   index.html │
│     *.Build.cs     CppParser       assets        archify JSON  *.svg   │
│     *.uplugin      UAssetScanner   states/ui     RuleEngine  report.md │
│  内置 archify 3.1（MIT）：JSON-IR → SVG/HTML + 布局门禁 + 自动修复        │
└───────────────────────────────────────────────────────────────────────┘
                                │ 可选（深度模式）
                     ┌──────────▼───────────┐
                     │ 用户本机 UE 引擎       │ UnrealEditor-Cmd + Python
                     │ （只读导出 JSON）      │ 不打包引擎，不修改工程
                     └──────────────────────┘
~~~

分层原则：
- **Host 插件只做编排**：选目录、起子进程、收进度、存结果、注册工具；
- **解析内核是纯 Node CLI**：可被插件、CI、独立 App 复用，不依赖 DSH；
- **事实层是唯一契约**（ProjectFacts v1，JSON Schema 版本化）；
- **合成层是纯函数**（facts → archify JSON），同一 facts 永远出同样的图；
- **Client 只读事实与图**，不参与解析。

---

## 4. 事实模型（最该先定下来的东西）

ProjectFacts v1（节选）：

~~~jsonc
{
  "schemaVersion": 1,
  "project": { "name": "Exhibit", "engine": "5.7", "uprojectPath": "...", "modules": [], "plugins": [] },
  "configs": {
    "gameInstanceClass": "BP_ExibitGameInstance_C",
    "defaultGameMode": "BP_ExhibitGameMode_C",
    "defaultMaps": ["L_PersistentLevel"],
    "collisionChannels": [{ "name": "Interact", "index": 1 }],
    "inputContexts": [{ "asset": "IMC_DefaultContext", "priority": 0 }]
  },
  "types": [
    {
      "id": "UExhibitGameInstance",
      "kind": "class",
      "parent": "UGameInstance",
      "module": "Exhibit",
      "source": { "file": "Source/.../ExhibitGameInstance.h", "line": 16, "endLine": 60 },
      "properties": [{ "name": "HUDWidgetClass", "type": "TSubclassOf<UUI_HUDWidget>", "specifiers": ["EditDefaultsOnly"] }],
      "functions":  [{ "name": "Init", "override": true, "line": 20 }],
      "delegates":  [{ "name": "OnStateChanged", "kind": "dynamic-multicast" }]
    }
  ],
  "edges": [
    { "kind": "inheritance", "from": "UGameFlowSubsystem", "to": "UGameInstanceSubsystem", "confidence": 1.0, "evidence": "e12" },
    { "kind": "composition", "from": "AExhibitCharacter", "to": "UInteractComponent", "via": "CreateDefaultSubobject" },
    { "kind": "call",       "from": "AExhibitGameMode::BeginPlay", "to": "UGameFlowSubsystem::StartFlow" },
    { "kind": "subscribe",  "from": "UUIManagerSubsystem", "to": "UGameFlowSubsystem::OnStateChanged", "via": "AddDynamic" },
    { "kind": "soft-ref",   "from": "FItemDataDefinitionTable", "to": "UItemDefinitionDataAsset", "via": "TSoftObjectPtr" }
  ],
  "assets": [{ "path": "Content/.../DT_DefaultItemTable.uasset", "type": "data-table", "class": "DataTable", "source": "uasset-header" }],
  "findings": [
    { "ruleId": "missing-with-editor-guard", "severity": "P0", "evidence": { "file": "...", "line": 78 },
      "message": "...", "fix": "...", "confidence": 0.99 }
  ]
}
~~~

要点：**每条边带 confidence + evidence**；图里画得出来的必须能点回证据；低置信度单独标「推测」，不混进结论。

---

## 5. 分析引擎（基于实读的技术事实）

### 5.1 项目发现
- 解析 .uproject：模块、插件、EngineAssociation（→ 版本探测）。
- 扫 Source/**/*.Build.cs：模块名、依赖列表、PCH 设置、模块类型（Runtime/Editor）。
- 扫 Plugins/**/*.uplugin：启用状态、模块类型。
- 解析 Config/*.ini：GameInstanceClass、GameMode、地图、碰撞通道、输入类。
- 扫 Content/**：**目录剪枝**（跳过 Intermediate / Binaries / Saved / DDC），只读 .uasset 包摘要。

### 5.2 C++ 解析（快速模式核心）
| 方案 | 可行性 | 取舍 | 结论 |
|---|---|---|---|
| tree-sitter-cpp + 宏预剥离 | ★★★★ | 容错、增量、快；UCLASS/GENERATED_BODY 会制造 ERROR 节点，需先替换为空 | **MVP 主方案** |
| tree-sitter-unreal-cpp（社区 fork） | ★★★ | 直接支持 UE 宏，但 fork 维护与许可需确认 | 备选 |
| 轻量 header 状态机 | ★★★ | 零依赖、只抽类/继承/成员清单，宏嵌套脆弱 | 兜底 |
| clang/libclang | ★★ | 必须有 compile_commands.json + 引擎头，等于要装引擎跑 UBT | 只进深度模式 |

做法：
1. 读文件 → 预处理：剥离/替换 UCLASS/USTRUCT/UENUM/UPROPERTY/UFUNCTION/GENERATED_BODY 标注（保留父类参数与属性类型文本）；
2. tree-sitter 建 AST → 抽类/父类/接口/成员/函数/委托/#include；
3. 函数体语义模式库：CreateDefaultSubobject（组合）、SpawnActor（创建依赖）、GetSubsystem<X>()（依赖）、AddDynamic（订阅）、Execute_X（接口调用）、NewObject、LoadSynchronous（性能规则）；
4. **generated.h 分层**：只用于补全 SuperStruct/反射标记，不作为独立源码节点，避免继承树被噪声画乱。

### 5.3 资产与反射
| 目标 | 离线（MVP） | 深度模式 |
|---|---|---|
| .uasset 包摘要 | ✅ 读文件头（magic 0x9E2A83C1、版本、名称表、Import/Export 表）→ 包路径、类名、外部依赖 | 同左 |
| AssetRegistry | ❌ 需编辑器/Commandlet | ✅ UnrealEditor-Cmd + Python 导出 |
| UClass 继承树 | ⚠️ 可从 UHT 生成头（Intermediate/.../UHT/*.generated.h）补全，前提是项目编译过 | ✅ 引擎内反射导出 |
| 蓝图逻辑/图表 | ❌ | ✅ 引擎导出（或 CUE4Parse 级别解析，版本漂移大） |

结论：**MVP 只承诺「类/继承/模块/资产类型与引用」**；蓝图流程图放深度模式，UI 上显式标注降级。

### 5.4 增量与性能
- 文件级缓存：path + sha1 + parserVersion。
- 依赖闭包：include + 类型引用 → 只重算受影响节点。
- 解析放子进程 + worker_threads；大工程降级（只解析 Public 头 + 高频类），先出 partial report。
- 目标：10 万行 < 30s；100 万行 < 5min；二次增量 < 5s。

### 5.5 准确度策略
- 不确定不猜：confidence < 0.8 折叠为「推测」。
- 每条结论带 evidence（file:line + 代码摘录）。
- 回归集：Exhibit（已知答案）+ 开源 UE 工程 golden test，节点级 diff。

---

## 6. 图合成器（facts → archify JSON）

每个图一个 Synthesizer，纯函数、可单测：

| 图 | 节点选择启发式 | 边规则 | 布局策略 |
|---|---|---|---|
| **架构图** | GameInstance/Subsystem 全收；Actor/Component 按引用数 Top-N；数据层按被引用数；上限 18 | 继承/组合/创建/订阅/GetSubsystem/调用 | 三层（跨关卡/World/数据）+ 边界框 |
| **状态机** | 名字含 State 的枚举、SwitchState 调用、CurrentState 字段 | 枚举值 + 调用点（CanSwitchTo 的 case 分支） | 主路径 + 分支/回环 |
| **流程图** | 从输入绑定（BindAction）出发 BFS 主链，挑代表性业务（交互/拾取/存档） | 调用/接口分派/UI 栈操作 | 6 泳道按职责 |
| **模块树** | 目录/模块 → 类型 → 关键成员 | 归属关系 | 横向树（模块多）/纵向树（层级深） |
| **类图** | 继承树 + 组合关系，上限 20 | 继承/实现/组合/依赖 | 三列，基类→项目类→叶子 |
| **依赖/数据流** | DataTable/DataAsset/GameUserSettings 的读写点 | 软引用/读写/加载 | 阶段行 |

**渲染与自动修复**：
1. 合成 JSON-IR → archify validate/render（子进程或库内调用）；
2. 收集 diagnostics（标签重叠、交叉、超宽）→ 自动调 labelAt/labelDy、移动节点、删次要边；
3. 最多 3 轮，仍失败降级（减少节点/换布局）并标注「自动简化」；
4. 通过 check-render-output.mjs 合成门禁（不依赖浏览器）；
5. 面板里渲染 SVG；导出时生成完整 HTML。

---

## 7. 规则引擎（问题清单）

### 7.1 规则来源
这次评审的 69 条 = 第一批规则库。三类：

| 类型 | 例子 | 实现 |
|---|---|---|
| 结构规则 | UCLASS 必须有 GENERATED_BODY；UPROPERTY 指针成员必须有 UPROPERTY | AST 查询 |
| 模式规则 | 「先改状态后建 UI」= DisableMovement() 在 PushUI 之前且无失败回滚 | 函数体模式库 |
| 工程规则 | Runtime 模块依赖编辑器模块；Build.cs 缺显式依赖 | Build.cs + 模块类型 |

### 7.2 规则格式（声明式优先）
~~~jsonc
{
  "id": "ui-softlock-before-push",
  "severity": "P0",
  "title": "先改状态再建 UI，UI 创建失败会软锁",
  "match": { "function": { "callsInOrder": ["DisableMovement", "PushUI"], "noRollback": true } },
  "message": "...",
  "fix": "...",
  "evidence": ["call-site"]
}
~~~
复杂规则用 TS 插件逃生（uelens-rule-* npm 包）。

### 7.3 输出
- 每条：severity、模块、规则、标题、证据（file:line + 摘录）、为什么、怎么改、置信度。
- 汇总：按级别/模块/规则三维统计 + 0-10 评分卡。
- 可配置：.uelensrc.json 忽略规则/阈值/开关。

---

## 8. AI 层（可选，不参与事实）

- 只做三件事：架构摘要（自然语言讲图）、问题归因与优先级、修复代码草案。
- 输入是 ProjectFacts 裁剪摘要 + 规则结果（token 可控），不是全量源码。
- 输出必须引用 evidence id；不引用的标「建议/推测」。
- 三种模式：离线（无 AI）、本地模型、云 API（用户自带 key）。
- 默认不上传源码，只上传结构摘要；可完全断网。

---

## 9. 技术选型（DSH 插件形态）

| 层 | 选型 | 说明 |
|---|---|---|
| 插件形态 | **Host bundle + Client bundle + Skill** | Host 跑解析编排，Client 出面板，Skill 教 agent |
| 插件脚手架 | package.json（dsh.bundle.patch + dsh.client）+ cordis.patch.yml + index.js apply + client.js + locale | 抄本机真实样板 dsh-blender-plugin |
| DSH API | defineTool + ctx.tools.register；ctx.fs；ctx.subprocess；ctx.slots.inject/register；ctx.layout.selectPanel | 版本 DSH 0.2.2-rc.1 |
| 目录选择 | dsh-host-directory-picker（native/browse） | 不能进 agent loop，只服务 GUI |
| 内核 | TypeScript + Node ≥ 20，pnpm monorepo | 与 DSH 解耦，可独立 CLI |
| C++ 解析 | tree-sitter-cpp（原生/WASM）+ 宏预剥离 | MVP 无需引擎 |
| 资产 | .uasset 头解析（自研 TS 或参考 UAssetAPI/CUE4Parse 的格式文档） | C# 库不直接可用，移植头部解析即可 |
| 图 | archify 3.1（MIT）JSON-IR + 渲染器 | 面板内联 SVG；HTML 用外部浏览器 |
| 缓存 | SQLite / JSON | 增量与历史 |
| 测试 | Vitest + golden facts（Exhibit 回归） | 保证同工程同图 |
| 打包分发 | plugin_manager install_bundle（目录绝对路径） | 安装/切换需审批，替换已装包需重启 |

> 关键约束（来自实读）：插件 UI 必须走 slot，**禁止 iframe 塞 HTML**；不要接管 app root；样式只用 --dsw-alias-* token；app.asar 虚拟路径只有 Host 进程读得到。

---

## 10. 扩展性设计

- **规则包**：npm 包或本地目录，.uelensrc.json 声明加载。
- **图模板**：声明式 mapping（diagram + select/groupBy/edges），不改代码。
- **解析器插件**：Parser 接口（canHandle/parse/version），后续接 Python/Lua/C#/蓝图。
- **UE 桥协议**：ue-bridge 只导出 JSON，协议版本化。
- **CI 模式**：uelens analyze --ci --fail-on P0，挂到打包流水线（独立 CLI）。
- **MCP**：如需给别的 IDE 用，可把 CLI 包成 MCP server（DSH 支持 MCP）。

---

## 11. 里程碑（1 人全栈估算）

| 阶段 | 内容 | 交付标准 | 预估 |
|---|---|---|---|
| **M0 插件骨架 + 扫描** | Host bundle 注册 ue_scan_project；目录选择；子进程扫描；输出 ProjectFacts | 在 DSH 里选 Exhibit → 看到模块/类/资产统计 | 3-5 天 |
| **M1 六张图** | facts → 架构/状态机/流程/树/类图；SVG 渲染；自动布局修复 | 复现本次 6 张图，节点差异 < 20% | 1.5 周 |
| **M2 面板与报告** | root main slot 全局面板：预览、切换、证据面板、导出 HTML | 非工程师可独立「选目录→看图→导出」 | 1 周 |
| **M3 规则引擎** | 前 25 条规则 + 评分卡 + 筛选；点证据跳源码 | 命中本次 5 条 P0 中 ≥4 条 | 1 周 |
| **M4 深度模式 + CLI** | 引擎探测、UnrealEditor-Cmd Python 导出、独立 CLI/CI | 蓝图/AssetRegistry 与编辑器一致 | 1.5 周 |
| **M5 打磨** | 增量/对比、规则包、错误处理、文档、示例工程 | 10 万行 30s、二次 5s | 1 周 |

**总计约 6-7 周**；M0-M2（约 3 周）即可在 DSH 里跑通「选文件夹→出图」，先内部用起来。

---

## 12. 验收标准（用 Exhibit 做基准）

1. 6 类图能自动生成，与本次手工版节点级 diff < 20%（允许少画，不允许画错）。
2. 规则命中本次 69 条中的 ≥60%，5 条 P0 中 ≥4 条。
3. 每张图、每条结论都能点回 file:line。
4. 10 万行 < 30s；二次增量 < 5s。
5. 报告 HTML 单文件离线可开；面板内 SVG 不依赖外部资源。
6. 安装/卸载走 plugin_manager，重启后状态正确。

---

## 13. 风险与对策

| 风险 | 影响 | 对策 |
|---|---|---|
| UE 宏导致解析抖动 | 类/成员漏抽 | 宏预剥离 + tree-sitter 容错 + generated.h 分层 + 置信度 + golden test |
| 巨量项目解析爆炸 | 卡死/超时 | 剪 Intermediate/Binaries/Saved/DDC；子进程 + 并发 + 缓存；先出 partial report |
| 多引擎版本差异 | 配置/资产格式漂移 | 探测 EngineAssociation/Build.version；版本适配层；不支持版本明确降级 |
| 二进制资产边界 | 蓝图不可见 | MVP 只到「类/引用」级；蓝图图放深度模式；UI 标注降级 |
| 图好看但结论错 | 信任崩塌 | 每条边 confidence+evidence；低置信度折叠；只看高置信度开关 |
| DSH 装配约束 | 装不上/不生效 | 走 plugin_manager；安装/切换需审批；替换已装包要重启；写入走 ctx.fs 并探测模式 |
| 授权合规 | 分发风险 | archify MIT（保留 LICENSE + 版权行 + THIRD_PARTY_NOTICES）；不分发引擎；UE/Epic 商标不暗示背书 |
| 隐私 | 源码外泄 | 默认本地分析不上传；AI 只用结构摘要；可断网 |

---

## 14. 本次会话可直接复用的资产

1. **图模板**：架构 / 状态机 / 工作流 / 树 ×3 / 类图（.archify/** 的 candidate JSON 可当合成器 fixture）。
2. **规则初稿**：Docs/ArchitectureReview.md 的 69 条 → 规则库种子。
3. **技术事实**：Docs/PluginTechResearch.md（DSH API、解析选型、授权、风险）。
4. **archify 踩坑清单**：相对路径、showcase 门禁、布局诊断修复、check-render-output.mjs 离线校验。
5. **报告结构**：概览 → 分层 → 生命周期 → 内存 → 性能 → 缺口 → 规范 → 路线图。

---

## 15. 分发与商业化（可选）

| 版本 | 内容 | 目标 |
|---|---|---|
| Free | 插件基础版 + 单工程报告（水印） | 获客、社区 |
| Pro | 全部图、增量/对比、导出、规则包 | 独立开发者/小团队 |
| Team | 多人报告、CI 集成、私有规则包 | 工作室 |
| Enterprise | 私有部署、深度模式、定制规则、审计 | 大厂 |

开源策略：**内核（parser + facts schema）开源**，插件 UI/规则包/深度模式闭源或商业授权。

---

## 16. 下一步（建议）

1. **本周**：确认插件形态（DSH 插件优先）与引擎版本范围（建议 5.3-5.7）。
2. **第 1 周**：搭插件骨架（Host + Client + Skill），注册 ue_scan_project，跑通目录选择 + 扫描 + facts 输出。
3. **第 2-3 周**：接 archify 合成器与自动修复，出 6 张图；面板内 SVG 预览。
4. **第 4 周起**：规则引擎 + 证据跳转 + 导出；之后深度模式与 CLI。

> 一句话：**先做 DSH 插件里「选目录 → 出图」这一条链路，3 周可验收；深度模式和独立 App 都是后话。**

---

## 附录 A：DSH 插件最小脚手架（照抄 dsh-blender-plugin）

~~~
my-ue-plugin/
├─ package.json        # name/version/type/exports + dsh.bundle + dsh.client
├─ cordis.patch.yml    # - insert: - id: my-ue-plugin  name: '@local/my-ue-plugin'
├─ index.js            # export function apply(ctx, config) {} / export const inject = ['tools']
├─ client.js           # window.__ModuleLoader__.load({ id, factory })
├─ locale/en.json      # meta.title / meta.description（中文加 zh.json）
└─ icon.svg
~~~

package.json 关键字段：

~~~json
{
  "name": "@local/dsh-ue-arch",
  "private": true,
  "type": "module",
  "exports": { ".": "./index.js", "./client": "./client.js",
               "./locale/*.json": "./locale/*.json", "./icon": "./icon.svg" },
  "dsh": {
    "bundle": { "patch": "./cordis.patch.yml" },
    "client": { "platform": "web", "immediately": true,
                "inject": ["@deepseek-ai/dsh-client-ui-conversation"] }
  }
}
~~~

Host 入口：export function apply(ctx, config) {}，注册用 ctx.effect/ctx.on 包裹并返回清理函数。
安装：plugin_manager 的 install_bundle，target 传包目录绝对路径；替换已装包需重启。

## 附录 B：建议仓库结构

~~~
uelens/
├─ packages/
│  ├─ core/        # 解析 + facts + 合成（纯 Node，无 DSH 依赖）
│  ├─ rules/       # 规则库与规则 DSL
│  ├─ cli/         # uelens analyze --ci（深度模式/CI 复用）
│  ├─ archify/     # vendored archify（MIT，含 LICENSE/THIRD_PARTY_NOTICES）
│  └─ dsh-plugin/  # Host + Client + Skill（package.json / cordis.patch.yml / client.js）
├─ fixtures/       # 小型 fake UE 工程 + Exhibit 回归快照
└─ docs/
~~~

## 附录 C：第一周任务清单

1. 建 monorepo + TS + Vitest；vendored archify。
2. ProjectScanner：.uproject / .uplugin / Build.cs / ini 解析 → project.json。
3. CppParser v0：剥宏 + tree-sitter 抽类/父类/成员 → types.json。
4. FactGraph v0：types + inheritance 边 + module 归属。
5. 架构图 synthesizer v0 + archify render → SVG。
6. DSH Host 插件骨架：ue_scan_project 工具，返回统计；目录选择打通。
7. DSH Client 面板 v0：显示统计 + SVG 预览。
8. 用 Exhibit 跑通，录一段 30 秒演示。
