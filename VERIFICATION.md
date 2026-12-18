# 验收记录

本次验证以用户提供的录像、截图和 CS2 参考菜单的 computer-use 实测为准。程序只绘制离线模拟场景，不连接游戏进程。

## 已实测通过

- 入口动画的进度、提示滑入和淡出，背景保持原亮度与清晰度，入口测试 714 帧通过。
- 菜单、Watermark、Hotkeys、Event Logs、Spectators、Profile、配置列表和库存卡片的离屏交互。
- 普通快捷键的创建、录制、取消录制、右键清除、Toggle/Hold、Visible、删除、保存和重载。
- Combo 快捷键的独立项逻辑。以 Rage → Global → Hitboxes 为例，右击单个 Stomach 会在原多选列表上方打开 Context，创建的编辑器只显示 Stomach。整框绑定保持原选择掩码，编辑器可从标题或右侧箭头打开右侧列表，取消 Stomach 后预览由 H, C, S, A, L, F 变为 H, C, A, L, F，原控件仍保持全选。
- 单选 Combo 的各选项右击不会创建热键 Context，原列表和值保持不变。
- Combo 独立项的按位保存、重载、解绑、删除、跨武器过滤以及旧版整框绑定兼容。

## 自动化结果

| 检查 | 结果 |
| --- | --- |
| build/combo-hotkey/test.cmd | 30/30 通过 |
| build/hotkey-check/check.cmd final | 90/90 通过 |
| build/unbound-audit/test.cmd events | 76/76 通过 |
| integration smoke | 1717 项通过 |
| widget smoke | 19348 个描述检查、10682 个卡片检查通过 |
| visual check | 99 张 PNG 通过 |
| profile、entrance、FPS、watermark、indicator、config review | 通过 |

2026-12-18 的最新构建还验证了两处生命周期改动。`Main::Run` 的异常路径使用作用域清理回收窗口类、窗口、ImGui 后端和上下文，`CConfig::Serialize` 为成功加载的配置建立 `Last` 快照，避免无变化的首次定时 Flush 重写文件。改动后重新通过上述 Combo、Hotkey、集成、配置、持久化和视觉检查。

## 仍需人工确认

- CS2 参考项目的观察者列表本轮只观察到空列表，非空观察者排序和头像状态未验证。
- 所有图标已经接入本地字体和现有资源映射，但尚未对每一枚 Source 2 SVG 做独立逐像素签名。
- 参考菜单的部分真实动画时长由实测帧间隔推定，报告中的离屏断言覆盖状态和布局，没有宣称每个时间参数都与原项目完全相同。
- 参考菜单中由用户后续修改的个人配置未纳入离线程序。参考环境中通过 computer-use 创建过的临时配置已按原选中项保留。

## Canonical remote build

After the resource-fetch update and file-ending fix, the canonical remote worktree at `C:\Users\Administrator\Desktop\hexsync-gui-remote-2` built successfully with `cmd /c "set HEX_OUTPUT=Release\Hexsync-Remote.exe&&build.cmd"`. The latest resulting executable SHA256 is `68B51731FF37BB1FF8ECFAE356448A3ACB8487A66FFF29926D801B104DBC1274`. The remote `main` branch is clean and synchronized with `origin/main` after the report commit.
