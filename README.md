# PathSim

**Pathfinding visualizer, map editor, and Lua scripting sandbox for Windows.**

<p align="center">
  <img src="ICON.png" width="120" alt="PathSim icon">
</p>

<p align="center">
  <b>See the search, not just the result.</b>
</p>

[English](#english) | [中文说明](#中文说明)

## English

PathSim is a Windows desktop tool for exploring pathfinding visually. Build a map, pick an algorithm, and watch the search expand step by step: explored nodes, dead ends, costs, and the final route are all rendered on the same canvas.

It is part map editor, part algorithm playground, and part Lua sandbox. You can use it to study A*, compare graph-search strategies, inspect how different map types affect a search, or prototype custom maps and movement scripts. All dependencies are bundled in the repository, and the PathSim source code is released under the MIT License.

Built with C++17, SDL3, OpenGL 3.3, Dear ImGui, Lua 5.4, and sol2.

### Highlights

- **6 map types:** square grid, isometric grid, flat-top hex, pointy-top hex, navigation graph, and navigation mesh
- **10 built-in algorithms:** BFS, Dijkstra, A*, A* for graphs, A* + funnel for navmesh, JPS, HPA*, Lazy Theta*, D* Lite, and Flow Field
- **Visual feedback:** explored nodes, paths, movement costs, and algorithm statistics
- **Map editing:** walls, movement costs, start and goal placement, map save/load
- **Lua scripting:** custom script maps, custom script algorithms, Lua ABE drawing, and moving entities
- **Project workspace:** maps, algorithms, scripts, and settings stay grouped in one project

### Build

Requirements:

- Windows 10/11 x64
- Visual Studio 2022 with the **Desktop development with C++** workload
- MSVC v143 toolset, C++17

Open `PathSim.sln`, select `Debug|x64` or `Release|x64`, and build. All third-party libraries are already in the repository; no package manager is required. Run the executable from the repository root so relative paths to shader and font files resolve correctly.

### Lua scripting

The `sim` API exposes map operations, algorithm operations, rendering, and entity control. Script maps and script algorithms are registered through `sim.map.writeIntoList` and `sim.alg.writeIntoList`; custom drawing goes through Lua ABE; `sim.unit` provides simple moving entities. The reference API data is in `config/PathSim_LuaAPI.json`, and a complete teaching project is included in `projects/demo`.

### Screenshots

<p align="center">
  <img src="docs/screenshots/demo_map.png" width="31%" alt="Script map">
  <img src="docs/screenshots/demo_alg.png" width="31%" alt="Script A* algorithm">
  <img src="docs/screenshots/demo_entity.png" width="31%" alt="Entity movement">
</p>

## 中文说明

PathSim 是一个 Windows 桌面端寻路可视化、地图编辑和 Lua 脚本沙盒。

创建地图、选择算法，然后一步一步观察搜索过程：探索过的节点、死路、代价和最终路径都会显示在同一块画布上。它既适合学习 A* 和图搜索，也适合比较不同算法在不同地图上的行为，或者用 Lua 试验自定义地图、算法和实体移动。

项目使用 C++17、SDL3、OpenGL 3.3、Dear ImGui、Lua 5.4 和 sol2 构建。

![PathSim 脚本算法截图](docs/screenshots/demo_alg.png)

### 功能

- **6 种地图类型**
  - 正方形网格
  - 斜45度等轴测网格
  - 六边形平顶网格
  - 六边形尖顶网格
  - 导航图
  - 导航网格
- **10 种内置算法**
  - BFS
  - Dijkstra
  - A*
  - 导航图 A*
  - 导航网格 A* + 漏斗算法
  - JPS
  - HPA*
  - Lazy Theta*
  - D* Lite
  - Flow Field
- **可视化**
  - 运行、暂停、单步
  - 探索节点、路径、代价和统计信息
  - 不同地图结构下的搜索过程对比
- **地图编辑**
  - 墙体、移动代价、起点、终点
  - 地图保存/读取
- **Lua 脚本**
  - 脚本地图
  - 脚本算法
  - Lua ABE 绘制
  - `sim.unit` 实体移动
- **项目工作区**
  - 地图、算法、脚本和配置按项目组织
  - 编辑器和运行日志

### demo 教学项目

`projects/demo` 是一个完整的 Lua 教学示例，包含三个脚本：

```text
projects/demo/
├─ script_map.lua         脚本地图
├─ script_algorithm.lua   脚本 A* 算法
├─ script_entity.lua      实体移动
├─ mapmod.json            地图类型注册
├─ almod.json             算法类型注册
└─ editor.json            编辑器标签
```

脚本里已经写了中文教学注释。运行顺序：

1. 打开 `demo` 项目。
2. 创建地图 `DemoScriptGrid`（mask 7）。
3. 运行 `script_map.lua` 查看脚本地图。
4. 选择算法 `DemoScriptAStar`（mask 11），运行 `script_algorithm.lua` 查看探索区域和路径。
5. 运行 `script_entity.lua` 查看实体移动。

地图、算法和实体脚本共用同一个 Lua 工作线程，切换脚本前请先停止当前脚本。如果脚本报错，先在编辑器里执行“操作 → 重载”，再继续运行。

### 构建

环境要求：

- Windows 10/11 x64
- Visual Studio 2022，安装“使用 C++ 的桌面开发”
- MSVC v143 工具集
- C++17

打开 `PathSim.sln`，选择 `Debug|x64` 或 `Release|x64`，生成即可。第三方库已经放在仓库内，不需要 vcpkg。运行程序时请把工作目录设为仓库根目录，否则着色器和字体等相对路径资源可能找不到。

如果运行时提示缺少 DLL，请把对应的 SDL3、FreeType 等运行时 DLL 放到可执行文件旁边，或加入 `PATH`。

### 目录结构

```text
PathSim.sln                  Visual Studio 解决方案
PathSim.vcxproj              工程文件
main.cpp                     程序入口
LuaAPI.h                     Lua API 实现
LuaApp.cpp                   Lua 工作线程
Map_Base.h                   地图实现
Arithmetic_Base.h            算法实现
config/                      设置、Lua API 文档、About/Guide JSON
projects/demo/               教学 demo 项目
docs/screenshots/            README 截图
sdl_Tools/                   SDL3、文件、日志等工具
ImGui/                       Dear ImGui
lua/                         Lua 5.4
sol/                         sol2
Clipper2/                    多边形/导航网格几何处理
freetype/                    FreeType
nlohmann/                    JSON
glm/                         向量、矩阵和坐标运算
TTFs/                        界面字体
```

### 常见问题

**运行地图/算法窗口时，好像运行了别的脚本？**

当前版本建议先停止正在运行的脚本，再点击目标脚本的“运行”。如果脚本处于报错状态，先使用编辑器“操作 → 重载”。

**打开后看不到地图/文字？**

确认启动时的工作目录是仓库根目录；缺少 `SDL3.dll`、`freetype.dll` 等运行库时，程序也会无法正常渲染。

**为什么脚本地图和原生地图不一样？**

当前脚本地图使用 `MAP_SCRIPT` 占位类型，网格数据、绘制和算法都在 Lua 脚本中；原生地图才使用引擎内置的网格结构。demo 中三个脚本各自复制了一份地图布局，修改布局时要保持同步。

### 第三方组件

PathSim 使用了以下第三方组件，它们遵循各自的许可证：

- SDL3
- Dear ImGui / ImGuiFileDialog / TextEditor
- Lua
- sol2
- Clipper2
- FreeType
- nlohmann/json
- glm
- glad
- stb_image

`TTFs/simhei.ttf` 仅用于界面文字渲染。该字体有独立授权，发布前请确认是否可以随项目一起分发；如果不能确认，请替换为开源字体（例如思源黑体 / Noto Sans CJK）。

### 致谢

感谢 SDL3、Dear ImGui、Lua、sol2、Clipper2、FreeType、nlohmann/json、glm 等开源项目。

测试、Lua 示例和部分文档整理由 DeepSeek 协助完成。

作者：zeray

### 许可

PathSim 自身的源代码采用 **MIT License**，完整文本见根目录的 `LICENSE`。

第三方组件遵循各自的许可证。`TTFs/simhei.ttf` 是单独的字体资源，不自动包含在代码的 MIT 许可中；发布前请确认字体授权，或替换为开源字体。
