# PlotJuggler 项目梳理与二次开发建议

更新时间：2026-04-01

## 1. 项目定位

PlotJuggler 是一个基于 Qt 的时序数据可视化与分析工具，核心特点是：

- 面向时间序列数据的加载、订阅、解析、变换和绘图。
- 支持文件型数据源和流式数据源。
- 通过插件机制扩展数据加载器、流式接入器、解析器和工具箱。
- 主程序负责界面、交互、插件管理和绘图编排，核心库负责数据模型与基础能力。

从工程结构上看，这是一个典型的：

- `CMake` 顶层组织工程
- `Qt Widgets` 桌面应用
- `核心库 + 主程序 + 多插件` 架构
- 同时兼容普通桌面构建和 ROS 生态构建的项目

## 2. 顶层目录结构

### 2.1 顶层目录说明

| 路径 | 作用 |
|---|---|
| `CMakeLists.txt` | 顶层构建入口，负责全局选项、依赖发现、三方库引入和子目录编排 |
| `COMPILE.md` | 官方编译说明，含 Linux / macOS / Windows 构建方式 |
| `README.md` | 项目介绍、功能概览、下载与使用入口 |
| `vcpkg.json` | Windows 下基于 vcpkg 的依赖清单 |
| `conanfile.txt` | 基于 Conan 的依赖清单 |
| `cmake/` | 依赖查找、自动下载、构建辅助脚本 |
| `plotjuggler_app/` | 主程序源码，包含 UI、交互、插件装载、图表窗口等 |
| `plotjuggler_base/` | 核心基础库，定义数据结构、基础接口、通用逻辑 |
| `plotjuggler_plugins/` | 插件集合，包含数据加载、数据流、解析器、工具箱等 |
| `3rdparty/` | 内置第三方源码或子模块式依赖 |
| `installer/` | Windows 安装器相关配置与脚本 |
| `docs/` | 项目文档、图片资源等 |
| `datasamples/` | 示例数据 |
| `.github/workflows/` | CI 配置，Windows / Linux / macOS / ROS 构建流程 |
| `tools/` | 辅助工具脚本 |

### 2.2 与发布相关的目录

| 路径 | 作用 |
|---|---|
| `installer/` | Qt Installer Framework 打包配置 |
| `appimage/` | Linux AppImage 打包相关内容 |
| `DEBIAN/` | Debian 包相关元数据 |
| `snap_core22/`, `snap_core24/` | Snap 打包配置 |

## 3. 代码架构拆解

### 3.1 `plotjuggler_base/` 核心层

这是最适合先读、先理解、先扩展的目录之一，主要承担：

- 时间序列数据对象与容器管理
- 基础插件接口定义
- 绘图部件基础行为
- 通用变换逻辑

从代码职责看，这一层定义了项目最重要的“抽象边界”：

- `DataLoader`
- `DataStreamer`
- `StatePublisher`
- `ToolboxPlugin`
- 各类时序数据结构与映射容器

建议重点关注：

- `plotjuggler_base/include/PlotJuggler/`
- `plotjuggler_base/src/plotdata.cpp`
- `plotjuggler_base/src/datastreamer_base.cpp`
- `plotjuggler_base/src/transform_function.cpp`

这一层相当于“平台内核”，主程序和插件都依赖它。

### 3.2 `plotjuggler_app/` 主程序层

这是最终生成 `plotjuggler.exe` 的部分，主要包括：

- 主窗口
- 停靠面板
- 曲线列表与树视图
- 各类对话框
- Transform 编辑器
- 插件管理器
- 主程序入口

从 `plotjuggler_app/CMakeLists.txt` 可以看出，主程序聚合了：

- 多个 `ui` 文件
- 主窗口逻辑
- 图表组件逻辑
- Lua / WASM 相关扩展功能
- 资源文件 `resource.qrc`

建议重点关注：

- `plotjuggler_app/main.cpp`
- `plotjuggler_app/mainwindow.cpp`
- `plotjuggler_app/plugin_manager.cpp`
- `plotjuggler_app/plotwidget.cpp`
- `plotjuggler_app/transforms/`

### 3.3 `plotjuggler_plugins/` 插件层

插件按类型组织，整体上可以分成几类：

| 类型 | 示例目录 | 说明 |
|---|---|---|
| 数据加载器 | `DataLoadCSV`, `DataLoadULog`, `DataLoadMCAP`, `DataLoadParquet` | 从文件中读取数据 |
| 流式数据源 | `DataStreamUDP`, `DataStreamWebsocket`, `DataStreamSerialPort`, `DataStreamMQTT` | 从网络、串口、协议桥中持续接收数据 |
| 状态发布器 | `StatePublisherCSV`, `VideoViewer` | 导出或发布当前状态 |
| 工具箱插件 | `ToolboxFFT`, `ToolboxQuaternion`, `ToolboxLuaEditor` | 分析、计算、交互式工具 |
| 解析器插件 | `ParserROS`, `ParserProtobuf`, `ParserDataTamer`, `ParserLineInflux` | 对消息格式做解析和转换 |
| 外部协议插件 | `PluginsZcm` | 第三方协议生态接入 |

多数插件通过 `Q_PLUGIN_METADATA` 注册，并以 `SHARED` 动态库形式构建后放入插件目录。

这意味着：

- 主程序和插件天然解耦
- 新功能优先考虑做成插件而不是直接改主程序
- 某些三方依赖缺失时，可以仅跳过对应插件而不影响主程序编译

### 3.4 `cmake/` 构建和依赖管理层

这里不是业务代码，但对二次开发非常关键，主要负责：

- 查找 Qt / Lua / fmt / JSON / LZ4 / ZSTD 等依赖
- 不存在时自动下载源码并编译
- 处理 Windows / Linux / macOS 的差异
- 控制构建开关和安装路径

这层决定了项目的“可构建性”和“可移植性”。

### 3.5 `3rdparty/` 第三方源码层

当前工程内置的第三方库比较多，例如：

- `qwt`
- `Qt-Advanced-Docking`
- `QCodeEditor`
- `color_widgets`
- `backward-cpp`
- `date`

它们大多直接参与编译。二次开发时应注意：

- 先确认是本项目逻辑问题，还是第三方库行为问题
- 尽量不要随意大改第三方源码
- 如果必须修改，建议做“最小补丁”并记录原因

## 4. 当前工程的实际构建特点

结合这次本地编译过程，可以总结出以下事实：

- Windows 官方推荐路径是 `Qt 5.15.x + Visual Studio 2019 + CMake`
- 项目支持 `Conan` 和 `vcpkg`
- 但项目自身也有一套 `find_or_download_xxx.cmake` 机制，缺部分依赖时可以回退到源码下载构建
- 插件并非全部强依赖，很多插件在依赖缺失时会自动跳过

本次构建中，以下可选插件因依赖缺失而被跳过：

- `DataLoadParquet`
- `DataStreamMQTT`
- `DataStreamZMQ`
- `VideoViewer`
- `ProtobufParser`
- `Zcm` 相关插件

这说明项目整体设计是“核心可用、插件按需增强”的扩展型结构。

## 5. 推荐的二次开发方式

### 5.1 优先顺序建议

推荐按下面的顺序进行二次开发：

1. 先理解 `plotjuggler_base`
2. 再理解 `plotjuggler_app/plugin_manager.cpp` 和主程序插件加载流程
3. 最后选择“插件扩展”还是“主程序改造”

原因是：

- 基础接口决定了你能以什么方式接入新能力
- 插件机制决定了你是否需要改动主程序
- 绝大部分定制需求都更适合做成插件

### 5.2 最推荐的开发方式：以插件扩展为主

如果你的目标是新增业务能力，优先推荐：

- 新增数据文件读取格式
- 新增在线数据源接入
- 新增消息解析器
- 新增分析工具箱

对应建议：

- 文件格式扩展：参考 `DataLoadCSV`、`DataLoadULog`、`DataLoadMCAP`
- 流式接入扩展：参考 `DataStreamUDP`、`DataStreamWebsocket`、`DataStreamSerialPort`
- 分析工具扩展：参考 `ToolboxFFT`、`ToolboxQuaternion`
- 自定义解析逻辑：参考 `ParserLineInflux`、`ParserDataTamer`

这样做的好处是：

- 与主程序低耦合
- 便于单独调试和维护
- 合并上游更新时冲突更少
- 发布策略更灵活

### 5.3 什么时候应该改主程序

只有在下面几类场景，才建议直接改 `plotjuggler_app/`：

- 主界面布局逻辑需要改变
- 多窗口 / 停靠 / 交互模型需要调整
- 插件加载机制本身要扩展
- 绘图行为和 UI 工作流需要全局变更
- 需要新增核心用户操作路径

如果只是“增加一种数据来源”或“增加一种处理算法”，通常不要直接改主程序。

### 5.4 推荐的开发边界

建议把自定义内容按边界拆开：

- 业务协议接入放插件
- 数据解码放解析器
- 计算逻辑放工具箱或 transform
- 仅把共性抽象放入 `plotjuggler_base`
- 仅把展示与交互放入 `plotjuggler_app`

这样可以避免后期出现“逻辑散落在 UI 层”的问题。

### 5.5 推荐的工程实践

- 新增插件时，先复制最接近的现有插件作为模板
- 保持一个插件只负责一件事
- 三方依赖尽量放在插件自己的 `CMakeLists.txt` 中做可选查找
- 缺依赖时优先“跳过该插件”，不要拖垮整个工程
- 对外协议和内部数据结构之间增加一层转换逻辑

## 6. 建议的阅读路径

如果是第一次接手这个项目，建议按以下顺序阅读：

1. `README.md`
2. `COMPILE.md`
3. 顶层 `CMakeLists.txt`
4. `plotjuggler_app/CMakeLists.txt`
5. `plotjuggler_plugins/CMakeLists.txt`
6. `plotjuggler_base/include/PlotJuggler/`
7. `plotjuggler_app/main.cpp`
8. `plotjuggler_app/mainwindow.cpp`
9. 一个简单插件，例如 `DataStreamSample`
10. 一个实用插件，例如 `DataLoadCSV` 或 `ToolboxFFT`

这条路径可以最快建立对“主程序-核心库-插件”三层关系的认知。

## 7. 推荐的二次开发切入点

### 7.1 新增文件格式支持

适合场景：

- 读取企业内部日志格式
- 解析传感器导出文件
- 适配自定义 CSV / 二进制文件 / 压缩文件

推荐做法：

- 参考 `DataLoadCSV` 或 `DataLoadMCAP`
- 新建 `DataLoadYourFormat` 插件
- 将原始字段映射为 PlotJuggler 的时序数据对象

### 7.2 新增实时数据源

适合场景：

- TCP / UDP / 串口 / WebSocket
- 自定义总线
- 设备遥测

推荐做法：

- 参考 `DataStreamUDP`、`DataStreamWebsocket`、`DataStreamSerialPort`
- 新建 `DataStreamYourProtocol`
- 将实时数据转换为统一时序写入接口

### 7.3 新增解析器

适合场景：

- 自定义消息格式
- 结构化文本或二进制协议
- 业务对象到曲线数据的映射

推荐做法：

- 参考 `ParserLineInflux`、`ParserDataTamer`
- 把协议解码和时序映射放在同一个解析层

### 7.4 新增分析工具

适合场景：

- 频域分析
- 姿态解算
- 自定义统计量
- 数据清洗和特征提取

推荐做法：

- 优先做 `Toolbox` 或 `transform`
- 参考 `ToolboxFFT`、`ToolboxQuaternion`

## 8. 推荐的优化方向

### 8.1 构建系统优化

这是当前最值得优先做的一类优化。

建议：

- 统一 Windows 依赖策略，优先只保留一种官方推荐方式
- 明确区分“核心必需依赖”和“可选插件依赖”
- 给可选插件增加更清晰的 CMake 开关，例如 `BUILD_PLUGIN_MQTT`、`BUILD_PLUGIN_ZMQ`
- 为 CI 和本地开发分别提供稳定 preset
- 对第三方下载增加镜像、缓存和超时控制

原因：

- 当前依赖来源较多，构建链比较分散
- Windows 下网络波动容易导致 Conan / 下载失败
- 可选插件虽可跳过，但开关不够集中

### 8.2 编码与跨平台兼容性优化

建议：

- 统一源码文件编码为 UTF-8
- 在 MSVC 下默认启用 `/utf-8`
- 对第三方源码的编码风险做一次扫描

原因：

- 本次 Windows 编译就遇到了编码导致的构建错误
- 这类问题隐蔽、难定位、跨平台复现差

### 8.3 插件管理优化

建议：

- 增加插件能力列表和依赖状态展示
- 启动时输出更清晰的插件加载日志
- 区分“插件存在但依赖缺失”和“插件未编译”
- 为用户提供插件启用/禁用配置界面

收益：

- 便于排查功能缺失原因
- 便于发行多版本产品

### 8.4 核心数据层优化

建议：

- 梳理大数据量场景下的内存分配热点
- 分析时间序列插入、合并、裁剪的复杂度
- 对高频实时流增加批量写入和降采样策略
- 为字符串型和数值型序列分别设计更明确的性能策略

适用场景：

- 高频采样数据
- 长时运行会话
- 大量曲线并发显示

### 8.5 UI 层优化

建议：

- 将重量级业务逻辑进一步移出主窗口类
- 缩减 `mainwindow.cpp` 的职责
- 将图表交互、插件控制、布局控制做更明确的模块拆分
- 对一些大型对话框增加 Presenter/Controller 层

原因：

- 主程序层文件较多，后期继续扩展时容易膨胀
- UI 与业务逻辑耦合度如果继续增加，维护成本会上升

### 8.6 测试与质量保障优化

建议：

- 给 `plotjuggler_base` 增加更系统的单元测试
- 给插件增加最小化样例测试数据
- 对常见文件格式建立回归测试
- 对主要 transform 增加数值正确性测试

收益：

- 更适合长期二次开发
- 更适合多人协作和持续集成

## 9. 如果用于企业内部二次开发，推荐的落地策略

推荐采用“尽量少改主干，多做自有插件”的方式：

- 保持上游 PlotJuggler 主体尽量干净
- 把企业自定义协议和业务逻辑做成独立插件
- 将企业内部补丁单独维护成少量小补丁
- 对发布版做自己的安装包和依赖收敛

推荐目录组织方式：

- 保留上游源码
- 在 `plotjuggler_plugins/` 下增加自有插件目录
- 或者单独维护外部插件仓库，通过 CMake 追加编译

这样做的好处是：

- 方便后续同步上游版本
- 降低 merge 冲突
- 更容易区分“上游问题”和“自定义问题”

## 10. 本地构建结果说明

本地已经成功生成：

- 便携版可执行目录：`artifacts/PlotJuggler-win64/`
- 主程序：`artifacts/PlotJuggler-win64/plotjuggler.exe`
- 安装器：`PlotJuggler-local-Windows-x64.exe`

本地构建时，为解决 Windows / MSVC 的源码编码问题，已在顶层 `CMakeLists.txt` 中加入：

- `/utf-8`

这个改动对后续 Windows 二次开发是有价值的，建议保留。

## 11. 总结

这个项目最重要的工程特征可以概括为：

- 核心基础库负责统一抽象
- 主程序负责 UI 和插件装载
- 插件负责大部分业务扩展
- 构建系统支持多平台，但 Windows 依赖链相对复杂

最推荐的二次开发路线是：

- 以插件开发为主
- 尽量少改主程序
- 把协议接入、文件支持、解析逻辑和算法工具模块化
- 优先优化构建稳定性、编码一致性和插件治理能力

如果后续要继续深入，建议优先做两件事：

1. 给可选插件建立统一的构建开关
2. 把你们自己的扩展能力全部插件化

