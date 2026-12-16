# Hexsync GUI

基于 Dear ImGui 和 Direct3D 11 的 Windows x64 独立桌面界面。包含可复用控件、快捷键、主题、库存布局和离线 3D 预览渲染器。所有操作都在本地窗口中完成，无需安装或运行游戏。

## 快速开始

安装 Visual Studio 2026 的 C++ 桌面开发工作负载和 Windows SDK（含 C++/WinRT、FXC 与 RC），在 PowerShell 中执行以下命令。

```powershell
gh repo clone Rw0ter/Hexsync-GUI
cd Hexsync-GUI
.\build.cmd
.\Release\Hexsync.exe
```

也可以在 VS Code 打开 `Hexsync.code-workspace`，按 Ctrl+Shift+B 编译。项目使用 MSVC x64、C++23 和静态运行库。中文界面使用系统安装的微软雅黑、宋体或 Noto Sans SC。

## 3D 资源包

首次运行 `build.cmd` 会通过 `fetch-assets.cmd` 从 [GitHub Releases](https://github.com/Rw0ter/Hexsync-GUI/releases/tag/assets-v1) 下载约 942 MiB 的模型、材质、动画与场景资源，校验 SHA-256 后解压至 `assets/`。编译时资源会嵌入程序，运行和再次编译都可以离线完成。下载中断时重新运行脚本即可续传。

如果构建机器无法访问 GitHub，可手动将 [Hexsync-3D-assets-v1.zip](https://github.com/Rw0ter/Hexsync-GUI/releases/download/assets-v1/Hexsync-3D-assets-v1.zip) 放入项目根目录下的 `build/` 文件夹后再编译。已持有配套资源的用户也可以将这 14 个文件直接放入 `assets/`。

打开 **Inventory**，将鼠标悬停在物品卡片上可预览角色外观。点击物品进入详情，按住左键拖动旋转预览，双击恢复视角。人物和手套使用各自的动画。菜单默认使用 HX 图标。如要使用个人头像，在编译前放入 `assets/Avatar.jpg`，该文件不受 Git 跟踪。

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

## 使用

直接运行 `Hexsync.exe`。点击头像切换主题或语言，右键控件设置快捷键，按 Esc 逐层返回。设置保存在程序旁的 `Hexsync.dat`。遇到无法读取的配置时，程序会保护原文件。退出后另存该文件，重新启动可恢复默认设置。

## 第三方组件

项目使用 [Dear ImGui](https://github.com/ocornut/imgui/tree/v1.92.5)、[Font Awesome Free](https://github.com/FortAwesome/Font-Awesome) 和 [Noto Sans](https://github.com/notofonts/latin-greek-cyrillic)。许可见 `third_party`。
