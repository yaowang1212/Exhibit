# UE 项目架构图插件 · 技术事实核查

> 调研对象：为「分析 UE 项目并自动生成架构图 / 流程图 / 模块结构图」的工具插件做可行性核实。
> 调研时间：2026-11-09；工作目录 `E:\Project\UEProject\Exhibit`（UE 5.7）；DSH 实现 checkout `E:\Software\Dsh\resources\app.asar\dsh\`。
> 本文只做调研，未改动任何源码或 `.archify` 目录。

---

## 0. 结论速览

| 问题 | 结论 |
|---|---|
| 做成 DSH 插件可行吗 | **可行**。Host 插件（Node ESM，跑在 DSH 主进程侧）+ Client 插件（浏览器 bundle，React slot）即可覆盖「选文件夹 → 分析 → 展示图」全链路；另有 skill 形态承载提示词/流程。 |
| 最重的依赖是什么 | MVP 只需 **Node ≥ 20**：解析 `.uproject/.uplugin/*.Build.cs/*.h/*.cpp` 与 `.uasset` 头部。**不需要装 UE 引擎**。 |
| 必须独立 App 的部分 | 仅在「深度模式」：调用 UE Editor / UE Python / Commandlet（需要用户本机已装引擎）、超大图交互（3D/万级节点）、以及需要复用 archify 完整 HTML 交互页时。 |
| 最稳妥的图表渲染 | archify 的 JSON-IR → SVG/HTML 产物；在 DSH 插件内**内联 SVG + React**展示，或导出 HTML 用系统浏览器打开（不要在插件里 iframe archify 页面）。 |
| 最大合规风险 | UE EULA 禁止再分发引擎源码/二进制；archify 为 MIT（可再分发，须保留版权与许可声明 + THIRD_PARTY_NOTICES）。 |

---

## 1. DSH 插件能力边界（基于本地 checkout 实读）

### 1.1 版本与真实路径（先钉死事实）

- DSH Desktop：`0.2.2-rc.1`（`E:\Software\Dsh\resources\app.asar\package.json`，`name: @deepseek-ai/dsh-desktop`，`license: MIT`）。
- 运行时：`@deepseek-ai/dsh-desktop-runtime` `0.2.2-rc.1`（`E:\Software\Dsh\resources\app.asar\dsh\package.json`）。
- 本机 profile：`DSH_PROFILE=desktop`、`DSH_HOME=C:\Users\YaoWang\.dsh`、`DSH_PROFILE_DIR=C:\Users\YaoWang\.dsh\profiles\desktop`。
  - `profiles\desktop\package.json` 里有 `dsh.profile.bundles` 数组（真实清单：`@deepseek-ai/dsh-base`、`@deepseek-ai/dsh-web-app`、`dshmarket`、`dsh-ops`、`dsh-ppt`、`@dsh-external/dsh-blender-plugin` 等）。
  - `profiles\desktop\cordis.patch.yml` 是用户 patch 层（`- id: ui-theme\n  name: ...\n  config: ...`）。
- **本机已安装的真实第三方插件样例**：`C:\Users\YaoWang\.dsh\plugin-src\dsh-blender-plugin`（v2.6.2，BSD-3-Clause，含 Host `lib/index.js` + Client `lib/client.js` + 15 个工具 + 随包 skill），是写 UE 插件时最值得抄的工程样板。
- 注意：`app.asar` 是虚拟路径，**只有 Host 进程自身的 fs 读得到**；shell、glob/grep（原生 ripgrep）、node、pnpm 都读不到（该限制写在 `dsh-agent-preset/skills/cordis-plugin-development/SKILL.md`）。因此调研脚本里我们用 runtime 的 fs 读 asar 是可行的，但**插件发布/调试脚本不要依赖直接 cat asar 内文件**。

### 1.2 扩展形态（四类 + 一个装配层）

| 形态 | 本质 | 能做什么 | 判定依据（真实文件） |
|---|---|---|---|
| **Host 插件 / bundle** | 跑在 DSH 主进程的 Node ESM 包，可注册服务（工具、提示词段、会话投影等） | 注册自定义 tool、读写文件、起子进程、发网络请求、注册 skill provider、读写插件配置 | `cordis-plugin-development/references/host-plugin.md`；`dsh-tool-todo/lib/index.js`；blender 插件 `src/index.ts` |
| **Client 插件（Web UI 插件）** | 浏览器侧 bundle，React 组件注册进宿主 slot | 加自定义页面/面板/按钮/聊天行/设置项 | `references/ui-plugin.md`；`templates/decoration/{package.json,client.js}`；`dsh-client-modules/lib/index.js`（`parseDshClient`） |
| **Skill** | 磁盘上的 `SKILL.md`（YAML frontmatter），按需加载的说明/流程包 | 注入领域知识与操作流程，不直接执行代码 | `dsh-skill-filesystem/README.md`（skill 格式）；`dsh-agent-preset/skills/*/SKILL.md` |
| **MCP server** | 通过 `dsh-mcp-client` 接外部 MCP（stdio / streamable-http） | 把外部工具的 tool 直接挂到 `ctx.tools`（命名 `mcp__<server>__<tool>`） | `dsh-mcp-client/README.md` |
| （装配层）**bundle patch** | `package.json` 的 `dsh.bundle.patch` 指向 YAML patch | 把插件行 insert 进 profile 组合，决定加载/配置 | `host-plugin.md`；真实样例 blender 插件 `cordis.patch.yml` |

补充：`dsh-agent-preset`（agent preset）是「agent 配置组合」，不是插件；但插件可随包提供 skill（blender 插件即用 `ctx.skills.registerProvider` 注册 `skills/blender-modeling/`，rank=600，用户 `~/.dsh/skills` 的 400 覆盖它）。

### 1.3 逐项能力核查

**① 注册自定义工具 —— 可以。**
- 真实 API：`import { defineTool } from '@deepseek-ai/dsh-tools'`，然后 `ctx.tools.register(defineTool({ name, description, parameters, output, execute }))`；模块需声明 `export const inject = ['tools', ...]`。
- 证据：`dsh-tool-todo/lib/index.js`（内置 todo 工具，`inject = ["tools","sessionProjections"]`，完整 `parameters/output.render/execute` 结构）；blender 插件 `src/index.ts` 用 `const vTool = (spec) => defineTool({...})` 包了一层统一 sanitize，再 `ctx.tools.register(...)`。
- 工具会**自动出现在模型可用工具列表**（注册即生效，registry 参与 system-prompt 组装），细节见 `dsh-tools/README.md`。

**② 在 Web GUI 加自定义页面/按钮 —— 可以，但必须走 slot，不能接管页面。**
- 页面：布局包声明 root 级 `main` keyed slot，全局面板用 `ctx.layout.selectPanel(id)` 切换（`dsh-client-ui-layout/README.md`：「Global panels occupy the root-scoped `main` keyed slot… The Plugins page contributes one of the shipped global panels」）。
- 按钮/局部 UI：注册进已有 slot，如 `conversation.composer.dock`、`conversation.session.header.utilities`、`conversation.session.header.corner`、`sidebar.panellist`、`settings.section`、`shell.overlay`。
- 硬约束（`references/practices.md`）：**不要用 iframe 塞 HTML 页面**（拿不到主题 token / 明暗 / locale）；不要替换 app root 或往 `document.body` 追加第二个应用；不要 require 宿主 UI primitives 包；样式只用 `--dsw-alias-*` token。
- Client bundle 真实写法（`templates/decoration/client.js`）：`window.__ModuleLoader__.load({ id, factory(require){ const React = require('react'); ... return { inject:['slots'], apply(ctx){ ctx.slots.inject('conversation.composer.dock', () => ctx.slots.register({...}, Component)) } } } })`。

**③ 调用本地可执行文件 / Node 脚本 —— 可以。**
- 插件代码是普通 Node 进程代码：blender 插件直接 `import { spawn, execFileSync } from 'node:child_process'`，用 `spawn(process.execPath, [server.mjs, '--port', ...])` 拉起自己的 Node 后端，并用 `probeHttp` 轮询端口。
- 也可用宿主服务 `ctx.subprocess`（`dsh-subprocess`：解析可执行文件、带 argv/cwd/stdio/env、可终止整棵进程树；`dsh-subprocess-local` 提供本机实现）。注意该接口**不做 shell 解释**，命令必须显式 argv。

**④ 读写工作区文件 —— 可以，且受沙箱约束。**
- 服务契约：`ctx.fs`（`dsh-fs`），提供 readText / readBytes / list / watch / writeText / editText / patchText / deleteFile / moveFile。
- 后端二选一：`dsh-fs-local`（本机普通文件）或 `dsh-fs-sandbox`（按 session 沙箱模式限制**写**：`read-only` 全拒、`workspace-write` 仅 workspace/temp、`danger-full-access` 不限；读不受限）。当前会话策略就是 `workspace-write`（见运行时上下文与 `dsh-fs-sandbox/README.md`）。
- 插件也可直接 `node:fs`（blender 插件用 `readFileSync/readdirSync` 读包内 skill 与配置）——但**直接 fs 不走沙箱策略**，发布时应优先用 `ctx.fs` 以保持与宿主策略一致。

**⑤ 发起网络请求 —— 可以。**
- 插件内直接用全局 `fetch()` 即可；`dsh-http-proxy` 会在启动时把 `HTTPS_PROXY` 等策略装到全局 dispatcher，LLM / web-search / HTTP MCP 与大模型请求共享同一出口策略。
- 若要「联网检索」作为工具能力，宿主已有 `web_search` / `web_fetch` 工具（本会话工具表即含），插件可直接调用同源服务，无需自建 HTTP 栈。

### 1.4 最小脚手架（真实字段）

目录：

```text
my-ue-plugin/
├─ package.json          # name/version/type/exports + dsh.bundle + dsh.client
├─ cordis.patch.yml      # - insert: - id: my-ue-plugin  name: '@local/my-ue-plugin'
├─ index.js              # export function apply(ctx, config) {}   /  export const inject = ['tools']
├─ client.js             # window.__ModuleLoader__.load({ id, factory })
├─ locale/en.json        # { "meta": { "title": "...", "description": "..." } }（中文再给 zh.json）
└─ icon.svg              # SVG/PNG/JPEG/WebP ≤ 256 KiB
```

关键 manifest 字段（照 `templates/decoration/package.json` 与 blender 插件实测）：

```json
{
  "name": "@local/my-ue-plugin",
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
```

- `dsh.client` 合法字段经 `dsh-client-modules/lib/index.js` 的 `parseDshClient()` 校验：`platform`(string, 必填)、`inject`(string[])、`external`(string[])、`immediately`(boolean)。
- Host 入口：`export function apply(ctx, config){}`，可选 `export const inject = ['tools']`、`export const Config = ...`；所有注册必须用 `ctx.effect`/`ctx.on` 包裹并返回清理函数（`host-plugin.md`）。
- 安装：用宿主工具 `plugin_manager` 的 `install_bundle`，`target` 传**包目录绝对路径**；不要手写 profile 的 `package.json`/`cordis.patch.yml`、不要在 profile 目录跑 pnpm。安装/切换/列清单等动作都需要审批；新 bundle 可 HMR 生效，**替换已装包需重启**。
- `list_plugins` 返回 `failed / overridden / restart-required` 三种状态，只有 `application: applied` 才算生效（`host-plugin.md`）。

### 1.5 「选文件夹 → 分析 → 展示图」的拆分结论

| 环节 | 在 DSH 插件内 | 说明 |
|---|---|---|
| 选文件夹 | ✅ Host 服务 `dsh-host-directory-picker`（native / browse 两种后端）；或 Client 侧自绘目录树 | 该服务只服务 GUI 宿主，不进 agent loop；浏览器后端一次一棵树 |
| 读项目文件 | ✅ `ctx.fs` + 沙箱策略 | 读不受限，写限定 workspace；项目在工作区外时建议申请 `danger-full-access` 或只读分析 |
| C++/资产解析 | ✅ Node 内跑（tree-sitter / 自研解析 / 起子进程） | 不需要引擎；重活可放 `ctx.jobs`/子进程避免卡主线程 |
| 生成图 | ✅ archify JSON-IR → SVG/HTML | 插件内渲染 SVG 最稳；HTML 交互页用外部浏览器打开 |
| 自定义页面/按钮 | ✅ root `main` slot + `ctx.layout.selectPanel` | 不要在 iframe 里塞 archify HTML |
| UE 深度反射（真正 UClass 树 / 蓝图图） | ⚠️ 需用户本机引擎 | 必须走「独立 App / 本地 CLI」形态，插件只做编排与展示 |
| 超大项目 / 3D 视图 / 万级节点交互 | ❌ 建议独立 App | 浏览器 slot 与 DSH 会话不适合重前端 |

---

## 2. UE 源码/资产离线解析选型

### 2.1 C++ 侧：UE 宏对解析器的实际影响

UE 的反射宏不是普通 C++：

- `UCLASS(...)` / `USTRUCT(...)` / `UENUM(...)` 出现在类型声明**之前**，展开依赖 UHT 生成的 `.generated.h`；
- `GENERATED_BODY()` 必须在类体首行，宏体在 `.generated.h` 中；
- `UPROPERTY(...)` / `UFUNCTION(...)` 是声明前的属性/函数标注；
- 未包含 `*.generated.h`、未定义 `UCLASS` 等宏时，任何严格 C++ 前端都会报语法错误或产生残缺 AST。

取舍对比（不编译、不装引擎为前提）：

| 方案 | 可行性 | 优点 | 代价/风险 |
|---|---|---|---|
| **A. tree-sitter-cpp（+ 预处理剥宏）** | ★★★★ | 容错解析、增量快、Node 原生/WASM 都有绑定；只抽「类名 / 基类列表 / 成员 / 模块归属」足够 | 原生 grammar 会把 `UCLASS(...)` 当表达式、`GENERATED_BODY()` 当函数声明，产生 ERROR 节点；需**先做宏剥离/替换**（把 `UCLASS(...)` 等替换为空、把 `GENERATED_BODY()` 替换为空），或改用社区 fork `taku25/tree-sitter-unreal-cpp`。GitNexus 的 PR #1439 就是「解析前剥离 UE 反射宏」的实例 |
| **B. 轻量自研 header 解析（正则/状态机）** | ★★★☆ | 零依赖、完全可控、只针对 UCLASS(`parent`) / UPROPERTY / UFUNCTION 的文本模式，误报可控 | 对模板、宏嵌套、条件编译（`#if WITH_EDITOR`）脆弱；不适合完整 AST，只适合「类-继承-成员清单」 |
| **C. clang/libclang + 真实编译数据库** | ★★（MVP 不可用） | 最准，能做类型/调用图 | 需要引擎头文件 + UHT 生成头 + `compile_commands.json`（UBT 可 `-Mode=GenerateClangDatabase` 生成），等于**必须有引擎、且要跑一次 UBT**；clangd 的 `compile_commands.json` + `GENERATED_BODY` 宏问题也是社区长期痛点（`boocs/unreal-clangd`、`boocs/Unreal-clang-tidy-guide` 专门处理） |
| D. 正则全量扫描 | ★★ | 最快落地 | 只能做「文件/模块级」粗图，不能做继承树 |

**建议**：MVP 用 A（tree-sitter-cpp + 宏预剥离）抽类/继承/成员；B 作为兜底（tree-sitter 未装时）；C 只放进「深度模式」，且明确要求用户本机有引擎 + 已生成 compile_commands.json。

### 2.2 反射与资产：不启动编辑器能拿到什么

| 目标 | 能否离线 | 依据/做法 |
|---|---|---|
| UClass 继承树 | ⚠️ 部分可以 | 运行期反射在内存里，离线拿不到；但 **UHT 生成头**（`Intermediate/Build/<Platform>/<Target>/Inc/<Module>/UHT/*.generated.h`）里含 `DECLARE_CLASS` / `Z_Construct_UClass_*` 等静态注册代码，其 `SuperStruct` 指向父类，可据此还原继承关系；前提是项目**至少编译过一次**。另可直接从源码 `UCLASS(...)` 的父类参数 + `*.generated.h` 交叉验证 |
| AssetRegistry 离线读 | ❌ 编辑器内是内存注册表；❌ 无独立「AssetRegistry.bin」可直接读（打包产物里才有 cooked 资产） | 离线枚举资产走 **`.uasset` 文件扫描 + 包头部解析**；要权威 AssetRegistry 必须跑编辑器/Commandlet（`UnrealEditor-Cmd.exe <uproject> -run=...` 或 `-ExecutePythonScript` 调 `unreal.AssetRegistryHelpers.get_asset_registry()`）→ 归入深度模式 |
| `.uasset` 头部 | ✅ 可以 | 头部 magic `0x9E2A83C1`，随后是 LegacyFileVersion / UE4/UE5 版本、TotalHeaderSize、FolderName、PackageFlags、NameCount/NameOffset、ImportCount、ExportCount，再跟名称表、Import/Export 表。可稳定拿到：资产包路径、资产类名（UClass 名）、外部依赖（Import 表）、对象名。**不能**拿到：Blueprint 图表逻辑、Material 节点、完整属性值（需版本化属性解析） |
| 成熟开源库 | ✅ | **UAssetAPI**（C#，MIT，读写 UE4/UE5 资产，含 UAssetGUI）；**CUE4Parse**（C#，Apache-2.0，社区最活跃的 UE 资产/包解析库，版本跟踪好）；UE5HeaderFileParser（NodeJS，MIT，专门解析 UE C++ 头文件） |

**.uasset 解析版式风险**：UE 每个大版本都可能改包结构（5.0→5.1→…→5.7 都动过），解析库必须按文件版本字段分支；UE 5.7 的新包格式若未被所选库覆盖，只能读「包摘要 + 名称表」这类稳定部分，并在 UI 上标注降级。

### 2.3 MVP 最小依赖 vs 深度模式

| | MVP（推荐先做） | 深度模式 |
|---|---|---|
| 运行依赖 | **仅 Node ≥ 20**（可选 tree-sitter 原生/WASM 绑定） | 用户本机 UE 5.x 编辑器 + UBT/UnrealEditor-Cmd + Python 插件 |
| 输入 | `.uproject`、`.uplugin`、`Source/**/*.h/.cpp`、`*.Build.cs`、`Content/**/*.uasset` 头 | 同左 + `Intermediate/.../UHT/*.generated.h` + AssetRegistry（命令行导出）+ 蓝图/材质 |
| 能力 | 模块依赖图、类继承树、子系统/接口关系、资产类型分布、C++→资产引用 | 真实 UClass 树、蓝图图表、资产引用图、编辑器内校验 |
| 平台 | Win/mac/Linux（纯 Node） | 主要 Windows（引擎路径/注册表） |
| 许可 | 只读用户项目文件，无引擎再分发 | 调用用户自己的引擎，不打包引擎 |

---

## 3. 既有工具与授权

### 3.1 现成的 UE 分析/文档工具（5–8 个）

| 工具 | 能力 | 许可/备注 |
|---|---|---|
| [UAssetAPI](https://github.com/atenfyr/UAssetAPI) | .NET 库，读写 UE4/UE5 `.uasset`/`.umap`；配套 [UAssetGUI](https://github.com/atenfyr/UAssetGUI) 可视化 | **MIT**（LICENSE 原文：`MIT License Copyright (c) 2020 - 2026 atenfyr`） |
| [CUE4Parse](https://github.com/FabianFG/CUE4Parse) | C# 的 UE 归档/包解析库，覆盖 IoStore/.pak/.uasset，版本跟踪最快 | **Apache-2.0**（LICENSE 原文：`Apache License Version 2.0`）；注意 NOTICE 保留 |
| [UE5HeaderFileParser](https://github.com/boyty01/UE5HeaderFileParser) | NodeJS 模块，扫描目录解析 UE C++ 头为 JS 对象（UE5 文档生成器的一部分） | **MIT**（`Copyright (c) 2024 boyty01`） |
| [tree-sitter-unreal-cpp](https://github.com/taku25/tree-sitter-unreal-cpp) | 面向 UE 宏的 tree-sitter C++ grammar fork | 仓库需自查 LICENSE（GitHub 页面未直接暴露；使用前确认） |
| [UEP.nvim](https://github.com/taku25/UEP.nvim) | 解析 `.uproject` 提供项目级信息与文件操作（Neovim） | 可作为「.uproject 解析」参考实现 |
| [vscode-unreal-python](https://github.com/nils-soderman/vscode-unreal-python) | UE Python API 文档/补全数据（含文档系统） | 提取 UE Python API 清单的现成来源 |
| [unreal-project-mcp](https://glama.ai/mcp/servers/tumourlove/DEPRECATED-unreal-project-mcp)（已 DEPRECATED） | MCP server：索引 UE 项目 C++（`indexer/cpp_parser.py`），可参考其解析策略 | 参考价值 > 直接依赖 |
| [archify](https://github.com/tt-a1i/archify) | 本机 skill：架构/流程/时序/ERD 等图，输出可交互 HTML（JSON-IR 渲染） | **MIT**，详见 3.2 |

> 说明：Epic 官方没有「离线项目架构图」工具；官方路线是编辑器内 AssetRegistry/Blueprint 引用查看器 + 自写 Commandlet，属于深度模式。

### 3.2 archify 授权核查（逐字结论）

文件：`C:\Users\YaoWang\.agents\skills\archify\LICENSE`、`package.json`、`skill-release.json`、`THIRD_PARTY_NOTICES.md`。

- 许可证：**MIT**。`LICENSE` 首行 `MIT License`，版权行 `Copyright (c) 2026 tt-a1i (Archify)` 与 `Copyright (c) 2025 Cocoon AI`。
- 版本：`package.json` → `"name": "archify", "version": "3.1.0", "license": "MIT", "type": "module", "engines": {"node": ">=18"}`；`skill-release.json` → `skillId: archify, channel: stable, version: 3.1.0, repository: https://github.com/tt-a1i/archify`。
- `"private": true` 的含义：**仅表示不发布到 npm registry，不是禁止再分发**；MIT 授权本身不因 private 字段受限。
- 能否随插件再分发：**可以**，条件是保留版权声明与许可全文。关键原文：
  - `"Permission is hereby granted, free of charge, to any person obtaining a copy of this software ... to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software..."`
  - `"The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software."`
  - `"THE SOFTWARE IS PROVIDED 'AS IS', WITHOUT WARRANTY OF ANY KIND..."`
- 附加注意：`THIRD_PARTY_NOTICES.md` 声明内置品牌图标来自 Simple Icons 16.28.0（集合 CC0，但**单个图标有各自许可/商标规则**：如 Angular CC-BY-4.0、Apache 系列 Apache-2.0 且受 ASF 商标政策约束）。再分发时**必须原样保留 THIRD_PARTY_NOTICES.md**，并避免用品牌图标暗示背书。
- 工程注意：archify 是「skill + Node CLI（`bin/archify.mjs`）」，不是 DSH 插件；把它接入插件有两条路：① 子进程调 `node bin/archify.mjs` 生成 HTML/SVG；② 直接复用其 JSON-IR schema 与渲染器代码（MIT 允许），但需保留声明。

### 3.3 UE 引擎相关：分发给第三方的注意点

1. **不可再分发引擎**：UE EULA 下，引擎源码/二进制/工具链只能给已接受 EULA 的授权用户；插件不得打包 `UnrealEditor.exe`、`UnrealEditor-Cmd.exe`、Engine/* 源码或 UBT。
2. **只读用户项目**：分析工具读取用户自己的 `.uproject/Source/Content` 属于正常使用；不要在未授权时上传项目内容到远端（隐私 + 商业保密）。
3. **UHT 生成物归属**：`*.generated.h` 由用户项目构建产生，随项目走；工具可以读，但不要把它当「引擎代码」再分发。
4. **Python API 是编辑器能力**：`unreal` 模块只在编辑器进程内可用；分发时要求用户自备引擎与版本，不要捆绑 Python 运行时。
5. **蓝图/资产内容版权**：解析出的蓝图逻辑、材质、音频引用属于用户/其素材授权方，导出图仅本地展示，不做二次分发。
6. **商标**：Unreal® 是 Epic 商标；插件命名/图标避免暗示 Epic 官方背书，描述用「Unreal Engine 项目分析」而非「官方工具」。

---

## 4. 风险点（5 条 + 缓解）

| # | 风险 | 为什么会翻车 | 缓解方案 |
|---|---|---|---|
| 1 | **巨量项目解析性能** | UE 项目动辄数万文件，`Intermediate/Binaries/Saved/DerivedDataCache` 体积巨大；一次性全量 AST 会卡死插件主进程与 DSH 会话 | 先 `git ls-files`/目录剪枝（跳过上述目录 + `*.generated.h` 之外的构建产物）；分模块并发 + 结果缓存（mtime/hash）；解析放子进程或 `ctx.jobs`，主线程只拿摘要；提供「只画模块级」快速档 |
| 2 | **生成头/宏干扰** | `*.generated.h` 里大量 `DECLARE_CLASS`、`GENERATED_BODY` 展开会产生海量噪声 AST；把它当用户代码会把继承树画乱 | 明确分层：用户头文件 → 类声明；`*.generated.h` → 仅用于补全 `SuperStruct`/反射标记；解析前统一剥宏；同一 UClass 只保留一条节点 |
| 3 | **多引擎版本** | .uasset 包结构、UHT 输出、模块命名在 5.0–5.7 间有差异；同一份解析器在 5.7 上可能读不出 5.7 新字段 | 从 `.uproject` 的 `EngineAssociation` + `Engine/Build/Build.version` 探测版本；解析库按 file version 分支；不支持版本明确降级为「仅模块/类级」并在 UI 标注 |
| 4 | **二进制资产边界** | 用户会期待「蓝图流程图」；但离线只能读包摘要/导入导出，蓝图 Kismet 字节码需要 CUE4Parse 级别解析且随版本漂移 | 产品上明确 MVP 只做「资产类型/引用/类名」；蓝图图作为深度模式（需编辑器导出）；对不可解析资产给降级占位而不是报错 |
| 5 | **许可合规** | 误打包引擎文件、漏掉 MIT/Apache NOTICE、用 Simple Icons 品牌图标暗示背书、上传用户项目 | 发布清单强制包含 `LICENSE` + `THIRD_PARTY_NOTICES.md`；CI 扫描 `Engine/`、`.uasset` 大文件；默认本地分析不上传；图标用原创/CC0 并保留 attribution |
| 6（附加）| **DSH 插件装配约束** | 插件安装/切换需审批，替换已装包要重启；`app.asar` 虚拟路径只能 Host 进程读；沙箱为 workspace-write 时写工作区外会被拒 | 用 `plugin_manager install_bundle` 正规安装；把「重启 DSH」写进安装向导；写文件走 `ctx.fs` 并先探测可用模式；不要依赖 asar 内路径做运行时读取 |

---

## 5. 推荐落地架构（一句话版）

- **Host 插件**（`@local/dsh-ue-arch`）：注册 3 个工具 —— `ue_scan_project`（选目录 + 扫描，返回模块/类/资产清单）、`ue_build_graph`（调用内置解析器，产出 archify JSON-IR）、`ue_export_diagram`（写 `Docs/*.html/svg`）；内部用 `ctx.fs` + 子进程跑解析，缓存到 workspace。
- **Client 插件**：在 root `main` slot 注册「UE 架构图」面板，展示 SVG 预览 + 类型切换（模块/继承/资产）；在 `conversation.session.header.utilities` 加入口按钮；数据通过 Host projection / Remote 读取。
- **Skill**：随包提供 `skills/ue-arch-analysis/SKILL.md`（解释扫描策略、降级规则、如何解读图），用 `ctx.skills.registerProvider` 注册（rank 600）。
- **深度模式**：独立 CLI（`ue-arch-cli`），检测本机引擎后调用 `UnrealEditor-Cmd.exe -ExecutePythonScript` 导出 AssetRegistry/UClass 树；插件只负责「发现引擎 → 提示安装 → 调 CLI → 展示结果」。

## 6. 参考来源

- DSH 运行时与文档（本地 asar）：`.../node_modules/@deepseek-ai/dsh-agent-preset/skills/cordis-plugin-development/{SKILL.md,references/host-plugin.md,references/ui-plugin.md,references/practices.md,references/user-actions.md,templates/decoration/*}`
- 内置包 README：`dsh-tools`、`dsh-fs`、`dsh-fs-sandbox`、`dsh-subprocess`、`dsh-skill-filesystem`、`dsh-client-modules`、`dsh-client-ui-layout`、`dsh-mcp-client`、`dsh-http-proxy`、`dsh-host-directory-picker`
- 真实插件样板：`C:\Users\YaoWang\.dsh\plugin-src\dsh-blender-plugin`（package.json / cordis.patch.yml / src/index.ts / src/client.ts）
- archify：`C:\Users\YaoWang\.agents\skills\archify\{LICENSE,package.json,skill-release.json,THIRD_PARTY_NOTICES.md,SKILL.md}`
- 在线：UAssetAPI `https://github.com/atenfyr/UAssetAPI`（MIT）；CUE4Parse `https://github.com/FabianFG/CUE4Parse`（Apache-2.0）；UE5HeaderFileParser `https://github.com/boyty01/UE5HeaderFileParser`（MIT）；tree-sitter-unreal-cpp `https://github.com/taku25/tree-sitter-unreal-cpp`；UEP.nvim `https://github.com/taku25/UEP.nvim`；vscode-unreal-python `https://github.com/nils-soderman/vscode-unreal-python`；unreal-clangd `https://github.com/boocs/unreal-clangd`；Unreal-clang-tidy-guide `https://github.com/boocs/Unreal-clang-tidy-guide`；GitNexus PR `https://github.com/abhigyanpatwari/GitNexus/pull/1439`
