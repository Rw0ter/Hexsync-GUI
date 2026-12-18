# Hexsync

Windows x64 单窗口界面演示。背景取自用户录像，主菜单、水印、Hotkeys、Event Logs 和 Spectators 分开绘制。所有设置、快捷键和物品预览均在程序内运行，不连接游戏进程或在线服务。

## 启动与操作

双击本次构建的 `Release\Hexsync-Offline\Hexsync.exe`。右上角的启动提示持续到约 10.94 秒，随后直接显示菜单。整个过程中场景保持原亮度和清晰度，单击背景或按 Insert、Delete、Esc 可跳过。首次运行显示 HVH 示例配置的 World 页。可用系统标题栏最大化或关闭，用边框调整窗口大小。

| 操作 | 结果 |
| --- | --- |
| 拖动菜单顶部空白或左上品牌区 | 移动主菜单 |
| 拖动水印、快捷键、日志条目或观察者标题 | 单独移动对应组件。位置按可移动距离的比例保存 |
| Insert 或 Delete | 在本窗口有焦点时切换显隐。文本编辑时 Delete 删除字符，快捷键录制期间不切换 |
| Esc | 取消编辑或逐层返回 |
| 单击左下账号 | 在右侧打开 Profile。可修改语言、独立比例、主题和强调色。可用空间不足时弹层会避让边缘 |
| 右上放大镜或 Ctrl+F | 跨页搜索。试试 `rage`、`bomb` 和 `hit chance`。可在结果内修改数值，点击路径或链接图标定位，滚轮浏览多组结果 |
| World → Bomb → Enabled 旁的 … → Progress Bar 旁的 … | 查看三级设置。Weapons、Hostages、Grenades、Windows 也有独立弹层 |
| Rage → Global → ＋ | 从 11 类快捷分组中添加或移除一组，也可用 Create Group 新建空组 |
| 分组内的 ＋、武器图标、组名、× | 从 35 项中添加成员，点已有图标移除，右键组名改名，点 × 移除该组。Global 保留 |
| 右键可绑定的设置，再点 New Hotkey | 立即添加 Unbound 并在旁边打开录键面板。按住和切换均只影响此程序 |
| 悬停库存卡片 | 查看物品名及提示。武器和手套可进入相应预览 |

## 添加热键

1. 例如，右键 Rage → Extrapolation 的滑条，点 New Hotkey。列表随新行展开，右侧 Key 行高亮时已经在等待输入。此时按键或单击鼠标会直接录入。新建滑条绑定采用该项默认值，模式为 Toggle，Visible 初始关闭。
2. 想暂时留空时，按一次 Esc 取消录键，再按一次收起编辑器。未绑定行仍保留。点已有行打开编辑器后，点 Key 行任意位置可重新录入。长键名可悬停滚动查看。
3. 在右侧调整目标值、切换 Toggle 或 Hold、打开 Visible。激活时才会在浮窗显示这条绑定。Delete 按钮只删除正在编辑的绑定。All Hotkeys 支持集中查看和修改。

## 离线预览

在程序目录运行以下命令，每次只打开一个实例。预览参数只替换本次运行的网络示例。主菜单和浮窗沿用该目录的本地设置。

| 命令 | 用途 |
| --- | --- |
| `.\Hexsync.exe` | 本地场景，周期性显示 VAR |
| `.\Hexsync.exe --preview-lobby` | 大厅，隐藏网络项 |
| `.\Hexsync.exe --preview-server` | 服务器场景，使用示例地址，间歇显示传输告警 |
| `.\Hexsync.exe --preview-alerts` | 强制模拟告警，方便核对颜色与密度 |

在 World → Windows → Watermark → Items 勾选对应的字段，才会显示该项。Windows 的 CPU、内存、显卡统计来自本机，帧率来自演示窗口。FPS 按约一秒内的实际帧数和时间计算，1% Low 同步刷新。没有可用数据时部分数值显示为短横线。首次生成的配置带有一行离线热键示例，有实际按键绑定时隐藏示例。打开 Event Logs 的设置可播放日志样例，设置关闭后可拖动已显示的日志。观察者只复现了空列表。

## 配置

设置存放在可执行文件旁的 `Hexsync.dat`。不同目录的程序各自读写自己的文件。请把程序放在可写目录，避免同时打开同一目录的两个实例。

- 点击顶部配置名打开列表。＋ 立即创建 Unnamed，重名时自动编号，当前选中项保持不变。左击名称进入行内编辑，按 Enter 或单击外部提交，按 Esc 取消。
- 列表支持筛选和按新建顺序、最近修改、名称排序。当前行的磁盘图标保存，其他行的下载图标加载。… 菜单支持复制、重复创建和移入回收列表。Share 只写本机剪贴板。点回收列表里的条目可恢复。
- 初始开启 Automatic Save。关闭后，只有手动保存才更新该预设的已存快照。切换预设时另记本地草稿，再次打开时恢复。启用自动保存会把当前修改写入快照。程序约每 1.5 秒检查本地变化，正常退出也会写入。
- 读取失败时程序保护原文件。若需从默认状态启动，先退出，另存并移走原配置再启动。
- 隐藏时空日志和空观察者列表会收起。默认水印和带示例行的快捷键窗口可继续显示。使用 World → Windows 调整浮窗项目。

测试和仍有差异的地方见 [核验记录](VERIFICATION.md)。

## 构建

解压到可写目录，安装 Visual Studio 2026 的 C++ 桌面开发工作负载和 Windows SDK（含 C++/WinRT、FXC 与 RC）。运行根目录的 `build.cmd` 即可生成 `Release\Hexsync.exe`。也可在 VS Code 打开 `Hexsync.code-workspace`，按 Ctrl+Shift+B 编译。

要把新构建与既有程序、配置隔离，可在根目录用 PowerShell 指定输出路径。

```powershell
New-Item -ItemType Directory -Force Release\Hexsync-Offline | Out-Null
$env:HEX_OUTPUT = 'Release\Hexsync-Offline\Hexsync.exe'
.\build.cmd
Copy-Item Release\*-LICENSE.txt -Destination Release\Hexsync-Offline
Remove-Item Env:HEX_OUTPUT
```

## 可移植资源边界

`src` 只包含 UI、状态、渲染器和资源访问协议，不承载 preview、模型、库存图片或材质包的原始文件。默认离线程序仍通过根目录的 `assets/` 和 `Hexsync.rc` 打包这些资源，方便独立运行。

要把 UI 移植到宿主模块，可以在初始化 UI 和 `CGraphics` 之前实现 `IAssetProvider`，再调用 `SetAssetProvider(...)`。当前协议按资源 ID 返回借用的字节视图，资源提供者必须保证这些字节在目录、纹理和模型使用期间保持有效。宿主可以把实现接到导出函数、动态接口、VPK/自有资源包或其他运行时目录，UI 代码和控件不需要修改。

默认实现 `EmbeddedAssetProvider` 只负责 Win32 `RT_RCDATA` 查找。它是离线演示的适配器，不是 UI 核心的一部分。后续接入 neverlose.dll 类项目时，替换 `IAssetProvider` 即可，避免把宿主调用、资源解包和大文件重新放进 `src`。

构建使用 MSVC x64、C++23 和静态运行库。图片、模型、字体和材质在编译时嵌入，可离线构建。中文界面使用系统安装的微软雅黑、宋体或 Noto Sans SC。

## 目录

| 路径 | 用途 |
| --- | --- |
| `src/App` | 窗口、DPI 与背景 |
| `src/UI/Controls` | 由 `CItems` 统一提供的控件和绘制方法 |
| `src/UI/Pages` | 页面、弹层、库存与预览布局 |
| `src/State` | 预设与本地设置 |
| `src/Render` | Direct3D 11、材质、动画和 HLSL |
| `src/Assets`、`assets` | 资源清单与配套素材 |
| `third_party` | Dear ImGui、后端与许可 |

在 `src/UI/Pages/PageGrid.cpp` 的分组中添加 `Toggle`、`Range`、`Choice` 或 `Next` 即可自动排版。自定义页面可以直接调用控件方法。

```cpp
const Group appearance{"APPEARANCE", {Toggle("Show Caption", 1), Range("Padding", 12, 48, "px")}};
CItems::Mark()->GroupBox({226, 106, 373, 0}, appearance);
CItems::Mark()->Row({226, 246, 373, 47}, Choice("Layout", "Compact|Comfortable"));
```

## 许可与来源

本机项目使用 [Dear ImGui](https://github.com/ocornut/imgui/tree/v1.92.5)、[Font Awesome Free](https://github.com/FortAwesome/Font-Awesome) 和 [Noto Sans](https://github.com/notofonts/latin-greek-cyrillic)。许可见 `third_party`。用户提供的头像及本地美术素材供本机使用，相关权利归各自所有者。
