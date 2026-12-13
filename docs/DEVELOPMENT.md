# 开发与验证

## 代码入口

| 文件 | 作用 |
| --- | --- |
| `windows/src/main.cpp` | Win32 主循环、输入回调、托盘和设置 |
| `windows/src/LuluScene.inl` | 头部、躯干、手掌、手腕落点与肩膀位置 |
| `windows/src/CatRenderer.hpp` | 键盘、前沿灯光与双侧浮动键帽 |
| `windows/src/CatPhysics.hpp` | 动作状态、弹簧、按键反馈、气泡生命周期 |
| `windows/src/LuluTestWindow.inl` | 试键窗口、临时便签和两个窗口共用的键帽反馈 |
| `windows/src/LuluActivity.hpp` | 只有活动时间时的备用动画判定 |
| `shared/KeySound.hpp` | LuluVoice 双音回应和呼吸合成，沿用旧版音量与模式字段 |
| `windows/lulu/` | 图集、图标和素材许可 |
| `tests/win-input/` | 按键状态、气泡与备用动画测试 |

## 验证桌面输入

先运行根目录的 `_build.bat` 和 `_test.bat`。退出已启动的噜噜，再用以下参数打开试键窗口。

```powershell
.\Lulu\Lulu.exe --test-keys
```

按 A、空格确认键帽文字。取消勾选「显示按键气泡」后，手和键盘仍会动。切换到其他应用后再次测试，查看右键菜单所示的输入状态。测试时只使用无敏感内容的按键序列。

通过菜单或启动参数 `--note` 打开便签，验证 A 和空格既能输入又能显示对应键帽。关闭气泡后验证文字输入，确认多行、全选、复制、关闭前确认和取消关闭。便签只从自己的编辑控件消息生成气泡，无需解析草稿内容。

`--check-animation` 可以让窗口标题显示输入、暂停、动画和键盘灯光的布尔状态。原始输入注册成功不一定能收到实际按键。普通输入框、桌宠自己的试键窗口和内部演示应分别验证。

## 离屏预览

执行 `_test.bat` 后运行 `.\build_preview\key_sound_test.exe build_preview` 可以导出 `lulu-voice.wav` 和各个轴体的音效。角色试听包含一次双音和随后几秒的呼吸，音量为 70%。测试比较持续抚摸和单次触发的波形，并验证静音和睡眠状态。

```powershell
.\_preview.bat
New-Item -ItemType Directory -Force build_preview/frames
.\build_preview\render_preview.exe build_preview/frames/f skins/capybara.kurocat 270 240 demo
.\windows\tools\check_lulu_feedback.ps1
```

`demo` 在进程内生成按键和鼠标动作，共输出 180 帧，按 30 fps 播放。回归脚本检查 L、空格、A 的键帽颜色和键盘前沿灯光。单张姿势可选 `idle`、`keys`、`mouse`、`sleep`、`lift` 或 `pet`，此时第一参数填输出 PNG 路径。

如已安装 FFmpeg，可生成 README 的预览图。

```powershell
ffmpeg -framerate 30 -i build_preview/frames/f%03d.png -vf "split[s0][s1];[s0]palettegen=max_colors=256:stats_mode=diff[p];[s1][p]paletteuse=dither=bayer:bayer_scale=4" -loop 0 docs/Lulu.gif
```

## 修改约定

只有确定的按键事件才能显示实际键名。备用动作不产生字母、计数或输入历史。识别到密码框时须清空气泡并阻止新的按键显示。提交前运行原生测试，改动渲染时额外检查各姿势和动态预览。
