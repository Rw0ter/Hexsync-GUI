# Hexsync GUI v3.0.4

Hexsync 是一个 Windows x64 单窗口界面项目，使用 C++23、Dear ImGui v1.92.9b 和 Direct3D 11。菜单、浮窗、按键绑定、配置和物品预览都在本地运行。演示数据不连接游戏或在线服务。

## v3.0.4 更新

- 移除菜单底部的胶囊提示。保存当前预设后，列表中的保存图标会短暂变为勾号，列表保持展开。
- 复制颜色、管理预设和刷新列表等操作不再弹出文字。悬停说明、输入校验和配置文件保护保持不变。

## v3.0.3 更新

- Windows 预览中，鼠标悬停在 Presets 列表的配置名文字上即显示系统 I 形光标。移到行内空白、操作按钮或拖动区域时恢复系统箭头。光标沿用 Windows 当前指针方案。

## v3.0.2 更新

- Presets 只在点击名称文字时进入重命名，输入框跟随文字宽度。点击行内留白或边缘会加载配置，右侧操作和保存按钮保留原有功能。名称最多 64 个 UTF-8 字节。
- 多选热键沿用绑定编辑器的缩写，例如 Hitboxes 的前三项显示为 `H, C, S`。Hotkeys 根据实际文字宽度调整数值区域。

## v3.0.1 更新

- 主菜单、下拉框、调色板、按键编辑器和悬停提示分别采样下层画面。搜索框与结果共用一层背景，内部卡片保留清晰的文字和图标。
- 水印、热键条目、观察者条目、指示器和事件日志共用半分辨率高斯背景。Hotkeys 和 Spectators 标题保留独立的底色、描边与阴影。
- 关闭菜单且没有可见热键时，Hotkeys 标题会淡出。Dynamic Header 只调整标题宽度。旧配置的热键透明度同时作用于背景、名称和数值。
- 沿用 v3 配置格式和完整资源包。新增着色器随源码提供，构建时编译并嵌入程序。

## 构建

1. 下载 [v3.0.4 源码](https://github.com/Rw0ter/Hexsync-GUI/archive/refs/tags/v3.0.4.zip) 并解压，或检出仓库的 `v3.0.4` 标签。
2. 安装支持 `/std:c++23` 的 Visual Studio x64 C++ 工具和包含 `fxc.exe`、`rc.exe` 的 Windows SDK。建议预留 6 GiB 可用空间。
3. 在项目根目录运行 `build.cmd`。编译完成后打开 `Release\Hexsync.exe`。资源会嵌入程序，运行时无须保留 `assets\`。分发程序时请一并保留 `Release\` 下的许可证。

首次构建会调用 `fetch-assets.cmd`，使用系统的 `curl.exe`、`certutil.exe` 和 `tar.exe` 下载、校验并解压资源。下载中断后可再次运行脚本续传。

**离线构建**只需要 [v3 完整资源 ZIP](https://github.com/Rw0ter/Hexsync-GUI/releases/download/v3/Hexsync-GUI-v3-assets.zip)。将压缩包按原名放在 `build.cmd` 旁边或 `build\` 内，无须解压或下载旧版补充包。也可以单独执行 `fetch-assets.cmd` 准备资源。

| 文件 | 大小 | SHA-256 |
| --- | ---: | --- |
| `Hexsync-GUI-v3-assets.zip` | 1,110,492,962 字节 | `f0b991cf52646200d28de62159d006fadecad1bf9a46372bc0fbf8f517162b4d` |

## 操作

首次启动进入 HVH 示例配置的 World 页面。单击背景或按 Esc 可跳过开场。预览使用 Windows 的系统鼠标指针。

| 操作 | 效果 |
| --- | --- |
| Insert 或 Delete | 显示或隐藏菜单。输入文字时 Delete 保留删除功能 |
| Ctrl + F、Esc | 打开搜索、逐层返回或取消当前编辑 |
| 拖动菜单顶部或浮窗标题 | 移动菜单、快捷键、观察者列表、水印和日志 |
| 右键控件或多选项 | 管理单个绑定、创建新热键、查看 All Hotkeys 或重置 |
| 单击 Key，按下目标按键 | 设置绑定。右键 Key 行清空当前按键 |
| 切换 Toggle / Hold | 分别使用按下切换、按住生效两种模式 |
| 单击顶部配置名 | 打开 Presets。用加号创建配置，点名称改名，点行内空白或 Load 切换，点保存图标保存当前配置 |

菜单缩放的 Auto 跟随系统 DPI。手动缩放以 125% 为设计基准，100%、125%、150% 分别对应 0.8、1.0、1.2 倍布局尺寸。小窗口会进一步限制缩放，保证界面可见。Windows Scale 独立调整浮窗。

## 配置

`Hexsync.dat` 保存在可执行文件旁，请选择可写目录。程序会定期落盘，关闭时再完成编辑和保存。升级前可备份旧文件。读取失败时会保留原文件并进入只读状态。

- **每套配置独立**。保存开关、滑杆、单选、多选、颜色和透明度、主题、强调色、语言、缩放、浮窗选项及绑定。热键保存目标、键位、模式、显示状态、覆盖值和 Toggle 的开关状态。
- **临时输入**。Hold 仅在按住期间生效。配置切换时，已按住的键需要先松开，避免误触发新配置。输入文字不会取消已开启的 Toggle。
- **共享偏好**。窗口位置、导航、收藏色和自动保存偏好跨配置共用。Safe Mode 不随配置切换。
- **手动保存**。关闭 Automatic Save 后，各自的未保存修改保留为草稿。切换配置或重启可继续编辑，按 Save 才更新手动快照。Duplicate 复制当前内容，Share 将单套配置复制到剪贴板。删除的配置可以恢复。

## 增加控件

在 `src/UI/Pages/` 中找到对应页面的构造函数，把一组控件放进 `pUi->Column(...)`。以下代码可以直接放进页面构造函数，随后将 `oPanel` 加入左列或右列。

```cpp
const auto pUi = CControls::Mark();

const auto oPanel = pUi->Group(
    "DISPLAY",
    pUi->Toggle("Show panel", true, {.iColor = 0x96a4ff, .sKey = "view/panel"}),
    pUi->Range("Opacity", 80, 100, "%", {.sKey = "view/opacity"}),
    pUi->Combo("Alignment", "Left|Center|Right", 1, {.sKey = "view/alignment"}),
    pUi->MultiCombo("Details", "Icon|Title|Value", 3, {.sKey = "view/details"}));
```

显式 `.sKey` 能在改名和重新分组后保留设置。省略时，页面会根据前缀、分组和标签生成键。单选值从 0 开始，多选使用位掩码，上例中的 3 选中前两项。行内颜色使用 `.iColor`，独立色块用 `Swatch`。需要下级面板时使用 `Next` 或 `.bMore`，并在 `Pages/Submenus/` 声明子项。

常规页面绘制和搜索共用 `CPageCatalog`。自定义布局可从当前菜单获取 `oMenu.Controls()`，使用 `DrawColumn`、`GroupBox` 或 `Row`。读取含热键覆盖的值用 `oMenu.Effective(sKey, iDefault)`，写入配置时保留基础值与覆盖值的区分。

### 窗口与浮窗

新弹层在绘制内容前调用 `oItems.Window(rcArea, CItems::EWindow::Popup)`。内部卡片用 `oItems.WindowCard(rcArea)`，避免对同一背景重复取样。窗口样式集中在 [Window.cpp](src/UI/Controls/Window.cpp)。主题颜色和透明度由 [MenuStyle.h](src/UI/Theme/MenuStyle.h) 管理。

浮窗绘制使用 [CHudPainter](src/UI/Hud/HudAppearance.h)。预览中的静态背景在窗口尺寸或图片变化时重新计算。动态背景宿主把画面提交到 ImGui 背景绘制列表后再调用菜单绘制，HUD 会按帧采样。自定义资源提供器需要提供构建生成的 126、127、128 号着色器资源，映射见 [Hexsync.rc](src/Assets/Hexsync.rc)。

观察者列表默认留空。可在渲染线程上调用 `oSession.Menu().SetSpectators({{"Alex", "avatar"}})` 传入本地展示数据，第二项为可选的图片资源键。调用 `SetSpectators({})` 清空。显示数据只在当前会话中保留。

## 模块与生命周期

| 目录 | 职责 |
| --- | --- |
| [App](src/App) | Win32 入口、窗口、帧循环、会话销毁 |
| [State](src/State) | 配置读写、版本迁移、草稿和恢复 |
| [UI/Controls](src/UI/Controls) | 控件声明、绘制、交互、色板、图标和提示 |
| [UI/Pages](src/UI/Pages) | 页面目录、左右列布局、二三级面板 |
| [UI/Menu](src/UI/Menu) | 导航、搜索、弹窗栈和配置列表 |
| [UI/Bindings](src/UI/Bindings) · [UI/Hud](src/UI/Hud) | 按键存储、输入、编辑器与浮窗 |
| [UI/Theme](src/UI/Theme) · [UI/Motion](src/UI/Motion) | 主题、尺寸和过渡动画 |
| [Render](src/Render) · [Assets](src/Assets) | Direct3D 设备、资源提供器、模型、着色器与资源清单 |

独立程序从 `CApplication::Mark()->Run(...)` 启动。集成时参考 [Application.cpp](src/App/Application.cpp) 和 [PreviewSession.cpp](src/App/PreviewSession.cpp)。

1. 宿主保持 ImGui 上下文、Win32 和 DX11 后端有效。使用自定义资源提供器时，在建立 `CAssetProviderScope` 前注册，并让资源作用域覆盖渲染器和字体图集的生命周期。
2. 加载独立的 `CConfig`，初始化 `CGraphics`，调用 `CApplication::Mark()->CreateSession(pConfig, pGraphics)`。每个会话拥有自己的菜单和控件。
3. 每帧先调用两个后端的 `NewFrame`，随后调用 `oSession.Frame(fDpi, bFocused)`。会话负责 ImGui 帧、绘制和提交。窗口过小时返回 `false`。
4. 销毁后端前调用 `oSession.Close()` 检查保存结果。重复关闭是安全的，析构时也会完成清理。

第三方许可见 [Dear ImGui](third_party/imgui/LICENSE.txt)、[Noto Sans](third_party/Noto-LICENSE.txt) 和 [图标字体](third_party/Icons-LICENSE.txt)。
