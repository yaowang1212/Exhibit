# 更新日志

> 本文件记录项目的所有重要变更。
> 格式参考 [Keep a Changelog](https://keepachangelog.com/zh-CN/1.1.0/)，版本号遵循语义化版本。
> 每个版本在 Git 中都有对应的标签，可在 GitHub 的 **Tags / Releases** 页面按版本浏览，或本地 `git tag -l` 查看。

## [未发布]

### 文档
- 新增 `README.md`（架构说明、构建步骤、设计思路）
- 新增本更新日志
- 为历史版本补齐 Git 标签 `v0.1` ~ `v0.8.3`

---

## [v0.8.3] - 2026-06-15

### 新增
- 存档系统骨架：`USaveGameSubsystem` + `UExhibitSaveGame`
- 自定义游戏用户设置持久化：`UExhibitGameUserSettings`

### 变更
- 重构音量管理，统一由音频子系统负责

## [v0.8.2] - 2026-06-15

### 变更
- UI 管理系统重构为**栈**架构，Widget 的创建/销毁与层级由 `UIManagerSubsystem` 统一接管

### 新增
- `OnWidgetBeforePop` 委托机制，允许 Widget 在出栈前执行清理（如停止 SceneCapture）

## [v0.8.1] - 2026-06-13

### 变更
- 重构源码目录结构，`Public/` 与 `Private/` 保持镜像

### 修复
- 修正多处拼写错误
- 替换已弃用 API

## [v0.8] - 2026-06-11

### 新增
- 背包系统：`UInventoryComp`、`UI_InventoryWidget`、`UI_InventorySlot`
- 可拾取物品 `APickableItem`

### 变更
- 优化 ESC 的关闭层级逻辑

## [v0.7.1] - 2026-06-04

### 修复
- 修复 UI 相关多处空指针崩溃隐患

## [v0.7] - 2026-06-04

### 新增
- 展品预览的轨道相机交互
- 视频设置界面 `UI_VideoSettings`

### 变更
- 音乐系统支持随场景切换曲目
- 优化加载进度反馈

## [v0.6] - 2026-06-04

### 修复
- 修复完整游戏流程中的多个 bug

### 变更
- 优化加载体验

## [v0.5] - 2026-06-01

### 变更
- 玩家控制器中分散的 UI 权限迁移至 `UUIManagerSubsystem` 统一接管
- 多个功能拆分为 `UGameInstanceSubsystem` 子系统

### 修复
- 修复子系统相关问题与小 bug

## [v0.4] - 2026-05-25

### 新增
- 系统 UI 界面
- 音乐系统：音量控制与曲目播放

## [v0.3] - 2026-05-20

### 变更
- `SceneCapture2D` 由「每帧捕获」改为「仅在打开详情 UI 时捕获」

### 新增
- 可交互接口 `IInteractableInterface`，所有交互统一走接口调用

## [v0.2] - 2026-05-17

### 新增
- 角色的射线检测
- 交互 UI

## [v0.1] - 2026-05-15

### 新增
- 基础数据类型、数据资产（DataAsset）与数据表（DataTable）
