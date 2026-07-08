# docs 文档入口

本目录用于沉淀 `drawLine` 项目的维护说明、功能地图与专题记忆，帮助后续开发者或 AI 在修改代码前快速建立上下文。

## 推荐阅读顺序

### 1. 总维护基线

- `docs/project-maintenance-guide.md`

用于建立项目整体认知，包括：

- 目录职责
- 根目录关键文件职责
- 固定构建环境路径
- AI / 开发者接手任务时应遵守的维护约束

### 2. 功能定位文档

- `docs/project-feature-map.md`

用于按“功能 → 目录 → 文件”快速定位修改范围，适合在明确任务后查找涉及模块。

### 3. 专题文档（按需阅读）

- `docs/architecture-refactor-memory.md`
  - 当任务涉及架构边界、控制器拆分、主窗口装配方式调整时阅读
- `docs/storage-path-settings-memory.md`
  - 当任务涉及设置页、路径持久化、导出目录、采集文件落盘链路时阅读
- `docs/packaging.md`
  - 当任务涉及 Windows 打包、安装包生成、发布脚本维护时阅读

## 使用原则

1. 先阅读 `project-maintenance-guide.md`，再决定是否进入功能地图或专题文档
2. 同一会话内若相关文档内容未变化，应优先复用已建立的上下文，避免重复通读
3. 文档的角色应保持稳定：
   - `README.md`：导航入口
   - `project-maintenance-guide.md`：维护基线
   - `project-feature-map.md`：功能地图
   - 其余文档：专题说明或专题记忆

本文件只作为文档导航页使用。