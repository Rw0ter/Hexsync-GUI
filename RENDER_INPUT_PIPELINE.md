# RENDER_INPUT_PIPELINE.md

## 范围与结论

本文记录当前 IDA MCP 对 `C:\Users\Administrator\Downloads\neverlose.dll` 的渲染、输入和 UI 状态链路，以及本工作区 `Hexsync` 的可复核实现对应关系。参考 DLL 的 IDA 基址为 `0x180000000`，文件 SHA-256 为 `eb6f5f94b4b22bfe21229570bac39ced871a6c9e70d61646714c25499bedaa59`。IDA 报告了 13,437 个函数、47,044 个字符串和独立的可执行可写 `.nlui` 段 `0x181369000–0x1819b0000`。

最可靠的链路如下。

```text
DllEntryPoint / loader thread
  -> sub_1803C93F0                 模块等待、初始化阶段、hook 安装
     -> sub_1801CF6D0              Win32/raw-input 与内部 hook 解析
     -> sub_1801CF0B0              dummy HWND + D3D11 device/swap-chain
     -> sub_180363B60              ImGui DX11/Win32 后端初始化
        -> sub_1803DAAC0           ImGui context/state 初始化
           -> sub_1803D6B10         ImGui IO 默认值、imgui.ini/log 路径
     -> function-pointer pair       Present/scene callback 安装点
        -> sub_1801CEBD0            每次回调的前置处理与原回调转发
           -> sub_1801CD870          被替换的 WndProc，Win32 输入分发
           -> sub_1801CDE70          UI/场景状态更新、菜单开关和资源状态
           -> qword_180CD1AF0        原始回调，精确目标语义尚未命名
              -> ImGui frame/render  内部调用点被 stripped，尚未定位到单一符号
                 -> D3D11 draw/present 由 DX11 backend 和 swap-chain hook 完成
```

上图中 `sub_1801CEBD0`、`sub_1801CD870`、`sub_1801CF0B0`、`sub_1801CF6D0`、`sub_180363B60`、`sub_1803D6B10` 和 `sub_1800FF4A0` 都有函数级 IDA 证据。最终的 ImGui `NewFrame`、`Render`、`RenderDrawData` 和确切 `IDXGISwapChain::Present` 目标仍需进一步在 stripped/内联代码中定位，不能仅凭字符串地址命名。

## 1. 参考 DLL 的初始化和帧入口

### 1.1 线程入口和生命周期

**函数** `sub_1803C93F0`，地址 `0x1803C93F0`，大小约 `0xDE8`。

**IDA 证据**

- 等待 `client.dll`、`engine2.dll`、`schemasystem.dll`，每 250 ms 重试，60 秒后 `FreeLibraryAndExitThread`。
- 枚举并记录 `client.dll`、`engine2.dll`、`scenesystem.dll`、`materialsystem2.dll`、`rendersystemdx11.dll`、`resourcesystem.dll`、`schemasystem.dll`、`tier0.dll`。
- 在 `0x1803C96BE` 调用 `sub_1801CF0B0`，随后在 `0x1803CA020` 调用 `sub_1801CF6D0`。
- 初始化阶段包含 `sub_1803C87F0`、`sub_1803C8900`、`sub_1803C8EE0`、`sub_1803C90C0`、`sub_1803C9300` 等状态/资源阶段。
- 字符串 `failed to hook present, dx11 swapchain`、`[error] failed to enable present hooks` 和 `present hook failed, unloading` 位于 `0x1803CA1BB` 附近。
- `0x1803C96E7` 写入/引用 `qword_180CD1AF0`，`0x1803C96EE` 写入/引用 `sub_1801CEBD0`。这是一组明确的原回调和自定义回调指针证据。

**解释**

`sub_1803C93F0` 是安装和卸载边界。它不等同于每帧 UI 函数。每帧入口更可能是由其安装的回调进入 `sub_1801CEBD0`，再由 `qword_180CD1AF0` 转发到原始渲染路径。

### 1.2 D3D11 探测和 hook 目标建立

**函数** `sub_1801CF0B0`，地址 `0x1801CF0B0`，大小约 `1563` 字节。

**IDA 证据**

- 注册 `neverlose_dummy` 窗口类并创建 100×100 的隐藏/辅助窗口。
- 设置 `DXGI_SWAP_CHAIN_DESC`，格式为 `DXGI_FORMAT_R8G8B8A8_UNORM`，`BufferCount = 1`，窗口化，`BufferUsage = 0x20`。
- 在 `0x1801CF260` 附近调用导入的 `D3D11CreateDeviceAndSwapChain`。
- 通过 vtable 位置准备 `create_vertex_shader`、`vs_set_shader`、`draw_indexed`、`draw`、`draw_indexed_instanced`、`draw_instanced`、`om_set_render_targets` 和 `om_set_render_targets_and_unordered_access_views` hook。
- 函数调用者是 `sub_1803C93F0`，调用点为 `0x1803C96BE`。

**解释**

该函数负责制造可解析的 D3D11 vtable 和交换链。它是后端 hook 的准备阶段，不是菜单状态或控件布局阶段。

### 1.3 hook 解析和输入底座

**函数** `sub_1801CF6D0`，地址 `0x1801CF6D0`，大小约 `3894` 字节。

**IDA 证据**

- 从 `user32.dll` 解析 `GetRawInputData` 和 `GetRawInputBuffer`。
- 通过内部解析器 `sub_1801D0610` 注册 `get_raw_input_data`、`get_raw_input_buffer`、`is_glowing`、`get_glow_color`、`create_move`、`input_view_sync`、`generate_primitives` 等接口。
- 被 `sub_1803C93F0` 在 `0x1803CA020` 调用。

**解释**

这是输入和游戏事件 hook 的安装阶段。它把 raw input 和内部事件入口放入长期存在的全局函数指针中。它不证明 UI 控件本身在这里绘制。

## 2. ImGui 和窗口后端

### 2.1 ImGui context 和 IO 初始化

**函数** `sub_1803DAAC0`，地址 `0x1803DAAC0`，调用者 `sub_180363B60`。

**证据**

- 先调用 `sub_1803D6B10(a1 + 40)` 初始化 ImGui 状态块。
- 初始化大量窗口、输入、字体/绘制相关字段。
- 该函数的调用链把后端初始化和 ImGui 状态对象绑定在同一个长期存在的 context 上。

**函数** `sub_1803D6B10`，地址 `0x1803D6B10`，大小 `544` 字节。

**证据**

- 设定 `imgui.ini` 和 `imgui_log.txt` 字符串。
- 清零 3048 字节状态区域并写入一组默认浮点、键盘和窗口参数。
- 调用者是 `sub_1803DAAC0`。

这说明 ImGui 状态是持久 context 的一部分。它与 `.nlui` 中的注册表/配置状态相邻存在，但 IDA 没有证明两者是同一个 C++ 对象。

### 2.2 DX11/Win32 后端安装

**函数** `sub_180363B60`，地址 `0x180363B60`，大小 `784` 字节。

**证据**

- 通过接口查询获取窗口句柄并保存到全局 `hWnd`。
- 调用 `sub_180362920` 完成设备相关初始化。
- 调用 `sub_180426730` 完成 Win32 backend 初始化。
- 代码引用字符串 `imgui_impl_dx11`，IDA 搜索在 `0x180363D49` 命中。
- 二进制包含 `Dear ImGui 1.93.0 WIP (19297)`，字符串地址 `0x1808A7700`。
- 二进制同时包含 `imgui_impl_dx11` 和 `imgui_impl_win32` 字符串，地址分别为 `0x1808AA090` 和 `0x1808AA0F0`。

**函数** `sub_180426730`，地址 `0x180426730`，大小 `480` 字节。

**证据**

- 查询高精度计时器并保存 `QueryPerformanceFrequency`/`QueryPerformanceCounter`。
- 将 backend 名称写为 `imgui_impl_win32`。
- 读取当前键盘布局和 locale。
- 依次加载 `xinput1_4.dll`、`xinput1_3.dll`、`xinput9_1_0.dll`、`xinput1_2.dll`、`xinput1_1.dll`，解析 `XInputGetCapabilities` 和 `XInputGetState`。

**未知项**

`sub_180362920` 的精确 DX11 backend 对应关系尚未完全反编译。字符串和调用关系足以证明 Win32/DX11 ImGui backend 存在，但还不足以把 `sub_180362920` 直接改名为 `ImGui_ImplDX11_Init`。

### 2.3 `sub_180362920` 的窄范围验证

**函数** `sub_180362920`，地址 `0x180362920`，大小 `0xED`，调用者为 `sub_1801CEBD0` 和 `sub_180363B60`。

**IDA 证据**

- 从传入对象的 vtable `+0x48` 调用接口，传入 `&unk_18058A4C0`，将结果保存到局部 `v5`。
- 对 `v5` 的 vtable `+0x50` 调用并读取 44 字节结果到局部 `v6`。
- 将 `v6[0]` 的低、高 32 位转换为浮点后写入 `dword_1811079B0` 和 `dword_1811079B4`，这与尺寸或视口状态的保存相符，但字段语义没有独立类型证据。
- 再通过全局对象 `qword_1811079E0` 的 vtable `+0x48` 把 `v5` 交给 `qword_181107A40`，随后释放 `v5`。函数以该调用的 HRESULT 是否非负返回成功。
- 函数没有字符串引用，也没有直接出现 `ImGui_ImplDX11_RenderDrawData`、`NewFrame` 或 `Render` 符号。

**结论边界**

这段代码可以确认是一次接口查询、尺寸读取和全局 DX11 相关对象登记的初始化子阶段。它不能单独证明是 ImGui DX11 backend 的完整初始化函数，也不能证明其中包含绘制提交。

## 3. 每次回调、输入和菜单状态

### 3.1 回调前置处理

**函数** `sub_1801CEBD0`，地址 `0x1801CEBD0`，大小约 `0x473`。

**IDA 证据**

- 参数形式是三个机器字，符合 hook callback 的宽泛形态。
- 首次进入时调用 `sub_180363B60`，建立 ImGui backend。
- 当菜单状态需要改变时调用 `SetWindowLongPtrA`，把窗口过程改为 `sub_1801CD870`，调用点 `0x1801CEE63`。
- 使用 `GetAsyncKeyState` 结果、原子计数器 `dword_180CD1E20`、`ClipCursor`、`GetCursorInfo` 和 `GetClipCursor` 管理焦点、鼠标锁定和菜单打开/关闭。
- 日志字符串 `[menu] %s via %s` 记录 `opened/closed` 与 `message/poll`。
- 在 `0x1801CEFD3` 调用 `sub_1801CDE70`，然后在 `0x1801CEFF8` 调用 `qword_180CD1AF0(a1, a2, a3)`。
- `qword_180CD1AF0` 的数据交叉引用只有三处，分别为 `0x1803C96E7` 的安装写入，以及 `0x1801CEBFC`、`0x1801CEFEF` 的回调读取。当前 IDA 结果没有把该全局解析为带有稳定名称的 IDXGISwapChain vtable 方法。
- 退出时递减 `dword_180CD1AA0`，说明存在并发/重入计数。

**解释**

`sub_1801CEBD0` 是当前最可信的帧/渲染回调前置入口。它先同步 UI 可见性和输入捕获，再转到场景状态更新和原始回调。它本身没有直接暴露 `ImGui::Render` 名称，因此不能把所有绘制调用都归因于它。

### 3.2 WndProc 输入分发

**函数** `sub_1801CD870`，地址 `0x1801CD870`，原型为 `LRESULT(HWND, UINT, WPARAM, LPARAM)`。

**IDA 证据**

- 对键盘消息 `0x100` 到 `0x10A` 的相关范围更新输入状态。
- 处理 `WM_MOUSEMOVE` `0x200`。
- 对 `0x201`–`0x20C` 和 `0x20E` 的鼠标按钮消息进入捕获路径。
- 对 `WM_INPUT` `0xFF` 调用 `GetRawInputData` 并校验 payload。
- 在事件分发前调用 `sub_1801C5510(Msg, wParam, lParam)`，并在另一分支调用 `sub_1800725E0(Msg, wParam, lParam)`。
- 被消费的消息返回 `0`。未消费消息通过 `CallWindowProcA(dwNewLong, ...)` 转发。
- 当 menu state 为打开时，使用 `ClipCursor` 限制鼠标，并在关闭时恢复之前的矩形。
- `WM` 以外的 Panorama 事件还会调用 `sub_1803BB180`、`sub_1800E46D0`、`sub_18021ACE0`、`sub_18021FC60`、`sub_18022CBC0`、`sub_180232450` 等路径。

**前端/后端边界**

`sub_1801CD870` 属于输入前端。它决定消息是否被 menu/UI 消费，后端只接收经过该边界的状态或原始 Win32 消息。IDA 没有证明 `sub_1800725E0` 就是 ImGui 的 `WndProcHandler`，只能确认它是 UI 输入分发链上的内部函数。

## 4. UI 注册、绑定和状态层

### 4.1 `.nlui` 模块边界

**证据**

- `.nlui` 为 `rwx`，范围 `0x181369000–0x1819B0000`。
- `0x181370000` 命中字符串 `ui._nl_register`，相邻脚本还包含 `ui._nl_get`、`ui._nl_set`、`ui._nl_remove` 和 unload 清理逻辑。
- 该段不是普通只读资源段，包含脚本/桥接数据和可执行代码。它表示 UI 注册和模块清理有独立边界。

### 4.2 绑定状态物化

**函数** `sub_1800FF4A0`，地址 `0x1800FF4A0`，大小约 `0x63FE`。

**证据**

- IDA 字符串引用包含 `menu_key`、`binds.`、`.field`、`.key`、`.value`、`.number`、`.label`、`.value_label`、`.format`、`.integer`。
- 该函数有多个循环和 `sub_180094930`、`sub_18004E4F0`、`sub_180066AB0` 等路径，表明绑定记录按稳定路径和字段写入，而不是每帧临时生成一组无状态控件。
- 这与 `.nlui` 的注册接口共同支持“注册表/配置状态先存在，绘制阶段读取”的前端模型。

### 4.3 ImGui 绘制证据的范围

- `0x1808A7988` 命中 `Forgot to call ImGui::NewFrame()?`。
- `0x1808A91B0` 命中 `ImGuiBackendFlags_RendererHasTexture...`。
- `0x18076AB18` 是 C++ lambda 类型名的一部分，包含 `draw_language_row` 和 `ImDrawList`，其数据交叉引用位于 `0x18031188A` 和 `0x180355670`。
- 这些证据证明菜单控件使用 `ImDrawList`/Dear ImGui 体系，但 stripped binary 中没有给出稳定的 `CMenu::Render` 风格函数名。

**未知项**

当前不能从这些字符串单独推出完整的“控件工厂 → 每个控件 draw 函数 → `ImGui::Render` → backend draw data”调用图。能够确认的是状态注册和 ImGui draw-list 类型同时存在，精确的函数边界仍需基于更窄的 RTTI/vtable 或调用点继续反编译。

## 5. 动画和时间状态

### 5.1 参考 DLL

- `sub_1801CEBD0` 使用 `GetTickCount64`、原子状态和 menu opened/closed 状态切换。
- ImGui context 初始化包含高精度计时器字段，Win32 backend `sub_180426730` 明确保存 QPC 频率和计数。
- 字符串 `frametime` 位于 `0x18006581F`，`framecount` 位于 `0x18007D6F7`，说明帧时间和帧计数会进入状态或脚本 API。
- `.nlui` 和 UI 文本中存在 `wm_framerate`、`framerate`、`frame_rate` 等统计字段。

### 5.2 本地实现

本地项目把动画留在前端状态，绘制只消费当前插值结果。

- `CMenu::Render` 在 `src/UI/Menu.cpp:373-384` 将 `io.DeltaTime` 截断到 100 ms、累计 `fTime`，并驱动 entrance 进度。
- `CItems::Animate` 在 `src/UI/Controls/Drawing.cpp:38-44` 以 `std::lerp` 和 `expf(-speed * Host.fDelta)` 更新稳定的 `Motion` map。
- popup alpha 在 `src/UI/Menu.cpp:270-281` 依据 `fTime - p.fStart` 插值，并把结果传给阴影、blur、gradient 和 border。
- `CGraphics::Animate` 在 `src/Render/Motion.cpp:205-234` 对模型 pose 做采样、插值和 `UpdateSubresource`。这是后端资源/骨骼更新，不属于菜单状态动画。

## 6. 本地可复核实现的完整帧链

### 6.1 Win32 到 ImGui 输入

`src/App/Main.cpp:13-37` 的 `Message` 先调用 `ImGui_ImplWin32_WndProcHandler`。处理器返回真值时消息停止向下传播。否则本地窗口处理 `WM_CLOSE`、`WM_DPICHANGED`、最小尺寸和系统命令，再交给 `DefWindowProcW`。

这与参考 DLL 的 `sub_1801CD870` 形成清晰对照。两者都把平台消息处理放在 UI 状态更新之前，但参考 DLL 使用窗口过程替换和 raw input hook，本地程序使用直接 Win32 WndProc。

### 6.2 初始化顺序

`src/App/Main.cpp:40-69` 的顺序为

1. 建立 `CMenu`、`CConfig`、`CGraphics`。
2. `CConfig::Load` 读取持久状态。
3. `ImGui::CreateContext`、DPI awareness、Win32 window 注册和创建。
4. `ImGui_ImplWin32_Init`。
5. `CGraphics::Init` 创建设备和交换链。
6. `ImGui_ImplDX11_Init`。
7. `CMenu::Init` 加载字体和 UI 初始页。

### 6.3 每帧顺序

`src/App/Main.cpp:73-103` 的顺序为

```text
PeekMessage / TranslateMessage / DispatchMessage
  -> ImGui_ImplDX11_NewFrame
  -> ImGui_ImplWin32_NewFrame
  -> CGraphics::Resize
  -> ImGui::NewFrame
  -> DrawBackdrop
  -> CMenu::Render
  -> ImGui::Render
  -> CGraphics::Draw
  -> CGraphics::Present
  -> 周期性 CConfig::Flush
```

`CMenu::Render` 内部先更新时间、焦点、隐藏状态、编辑状态、搜索、popup stack 和 theme，再创建全屏无背景窗口并获得 `ImDrawList`。入口和主要阶段位于 `src/UI/Menu.cpp:368-520`。

### 6.4 前端 UI 状态与后端绘制

**前端状态**

- `CMenu::Render` 的 `fTime`、`fDelta`、`bInput`、`bUsed`、`bSearch`、`sCapture`、`Stack`、`Motion` 和 `Scroll`。
- `CItems::Hover`、`Click`、`Drag` 和 `Input` 位于 `src/UI/Controls/Input.cpp:5-73`，只根据 ImGui IO 和当前 UI 坐标改变 menu 状态。
- `CConfig` 保存 preset、draft、autosave 和失败状态。`Flush` 位于 `src/State/State.cpp:394-434`，采用临时文件和 `MoveFileExW` 替换。
- `RenderPane`、`DrawMenu`、`Navigation`、`Hotkeys`、`Search` 和页面函数选择要显示的内容并生成 draw commands。

**后端绘制**

- `CGraphics::Init` 位于 `src/Render/Graphics.cpp:40-64`，硬件 D3D11 失败时回退到 WARP，并创建 flip-discard swap chain。
- `CGraphics::Resize` 位于 `src/Render/Graphics.cpp:66-89`，重建 back buffer、RTV 和 mipmapped blur textures。
- `CGraphics::Blur` 位于 `src/Render/Graphics.cpp:91-106`，插入 `ImDrawCallback`，复制当前帧、生成 mip，再绘制 rounded image。
- `CGraphics::Draw` 位于 `src/Render/Graphics.cpp:108-115`，绑定 RTV、清屏并调用 `ImGui_ImplDX11_RenderDrawData`。
- `CGraphics::Present` 位于 `src/Render/Graphics.cpp:117-120`，调用 `IDXGISwapChain::Present`。

前端通过 `ImDrawList` 写入命令和顶点，后端只消费 `ImDrawData` 和 GPU 资源。`Blur` 是两者之间的显式 pass boundary。

## 7. 证据矩阵

| 阶段 | 参考 DLL 证据 | 本地实现 | 状态 |
|---|---|---|---|
| loader/thread entry | `sub_1803C93F0`，模块等待、hook 初始化 | `wWinMain` → `Run` | 已确认 |
| D3D device/swap-chain | `sub_1801CF0B0`，`D3D11CreateDeviceAndSwapChain` | `CGraphics::Init` | 已确认 |
| Present hook install | `sub_1803C93F0` 的 present 错误字符串和函数指针写入 | 无 hook，直接 `Present` | hook 入口已确认，目标语义未完全命名 |
| ImGui context/IO | `sub_1803DAAC0` → `sub_1803D6B10` | `ImGui::CreateContext`, `GetIO` | 已确认 |
| DX11 backend | `sub_180363B60`，`imgui_impl_dx11` 字符串 | `ImGui_ImplDX11_Init`, `RenderDrawData` | backend 存在，参考的精确 init helper 未完全命名 |
| Win32 backend | `sub_180426730`，`imgui_impl_win32`, QPC, keyboard layout, XInput | `ImGui_ImplWin32_Init/NewFrame/WndProcHandler` | 已确认 |
| input dispatch | `sub_1801CD870`，raw input、mouse、keyboard、CallWindowProc | `Message` + `CItems::Click/Input` | 已确认 |
| UI retained state | `.nlui`、`ui._nl_register`、`sub_1800FF4A0` binding schema | `CConfig`, `CMenu::Stack`, `Motion`, `Scroll` | 已确认 |
| animation | QPC/frametime/framecount strings、menu state | `CItems::Animate`, popup alpha, pose sampling | 机制已确认，参考具体 easing 函数未完全恢复 |
| final draw submission | ImGui strings、ImDrawList RTTI、DX11 backend strings | `ImGui::Render` → `CGraphics::Draw` → `Present` | 本地已确认，参考的单一终点函数未命名 |

## 8. 未知项与后续最小查询

1. `qword_180CD1AF0` 的写入点和两个读取点已确认，但对应的原始交换链方法和 vtable slot 尚未通过对象类型或 vtable 内容单独确认。
2. `sub_180362920` 已确认执行接口查询、尺寸读取和全局对象登记，但尚未拆出与 `Init/NewFrame/RenderDrawData` 一一对应的独立函数。
3. 参考 DLL 中实际调用 `ImGui::NewFrame`、`ImGui::Render` 和 `ImGui_ImplDX11_RenderDrawData` 的函数仍是 stripped/内联形态，当前只有字符串、RTTI、context 初始化和 callback 证据。
4. `sub_1800725E0` 与 `sub_1801C5510` 的具体事件枚举和是否直接调用 ImGui IO 尚未确认。
5. `.nlui` 中注册脚本与 C++ menu draw-list lambda 的所有权关系尚未闭合。当前证据支持模块边界和稳定注册 API，不能断言其内部使用了本地 `CConfig` 结构。

## 9. 复核原则

- 地址和字符串属于 `neverlose.dll` 这份 IDA 数据库，不能直接迁移到另一版本。
- 参考 DLL 的 backend 版本字符串为 Dear ImGui `1.93.0 WIP (19297)`。工作区本地 README 标记的第三方版本为 `1.92.5`，两者的内部布局和 backend 行为不能按 ABI 等同处理。
- 本文将“字符串命中”“函数调用关系”“本地源码调用点”分开列出。没有把缺少 `RenderDrawData` 符号的部分写成已证明的函数名。
