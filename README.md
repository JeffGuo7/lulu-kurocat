# 水豚噜噜 · Lulu KuroCat

**[直接下载 Lulu.exe](https://github.com/JeffGuo7/lulu-kurocat/releases/download/v1.7.5/Lulu.exe)**　·　[完整 ZIP 包](https://github.com/JeffGuo7/lulu-kurocat/releases/download/v1.7.5/Lulu-v1.7.5-Windows-x64.zip)　·　[SHA-256 校验值](https://github.com/JeffGuo7/lulu-kurocat/releases/download/v1.7.5/SHA256SUMS.txt)

**Windows x64 · v1.7.5**　下载 EXE 后双击运行，无需安装或解压。更新前先从托盘退出旧版。

噜噜会跟着你敲键盘、握鼠标，听歌时还会戴上耳机。按住它拖到桌面一角，右键就能打开便签、测试按键或调整设置。

<p align="center"><img src="docs/Lulu.gif" width="450" alt="噜噜交替敲击按键，L、U 和 Space 从身体两侧浮起，然后伸手去握鼠标"></p>

<p align="center">应用内模拟按键预览</p>

## 下载与校验

- **单文件版**已内嵌角色图集和图标，日常使用只需 `Lulu.exe`。
- **完整包**另附使用说明、动画预览和授权文件。解压后运行 `Lulu/Lulu.exe`。
- **版本更新**见 [GitHub Releases](https://github.com/JeffGuo7/lulu-kurocat/releases/latest)。

程序尚未签名，Windows 可能提示发布者未知。在下载目录打开 PowerShell，运行以下命令，将结果与校验文件中 `Lulu.exe` 对应的一行比对。

```powershell
Get-FileHash .\Lulu.exe -Algorithm SHA256
```

## 先试 A 和空格

启动 `Lulu.exe`，右键噜噜，勾选「显示按键气泡」，打开「按键测试」。在测试窗口里按 A 和空格，噜噜身旁会分别出现 **A** 和 **Space**。按 Esc 关闭测试窗口。

切换到记事本打几个字，再右键噜噜。菜单第一行会告诉你最近一次输入的状态。

| 看到的状态 | 噜噜的反应 |
| --- | --- |
| 已收到键位 | 敲对应位置，键帽下沉变橙，弹出实际键名 |
| 仅收到节奏，未收到键位 | 双手交替敲击，气泡显示 `···`。无法区分 A 和空格 |
| 密码框内已暂停 | 闭眼，暂停按键动画并清除气泡 |

**已知限制**　本机在记事本中用实体键盘测试时只出现了 `···`。预览展示了可以获得具体键位时的效果。按键气泡显示键名，输入法最终选中的汉字不会出现在气泡中。

**想边写边看键帽？** 右键打开「噜噜便签」，在里面写一段文字，按 A 和空格时可看到对应键名。写好后点「复制全文」粘贴到需要的地方。便签仅在本次运行中保留草稿，不会自动保存。此功能只对便签窗口生效。

更多操作见 [使用说明与排查](docs/USAGE.md)。

## 从源码构建

在 Windows x64 上安装 Visual Studio 2022 或 Build Tools，选择「使用 C++ 的桌面开发」，包含 MSVC x64 编译器和 Windows SDK。在 PowerShell 里运行以下命令。

```powershell
git clone https://github.com/JeffGuo7/lulu-kurocat.git
Set-Location lulu-kurocat
.\_build.bat
.\Lulu\Lulu.exe
```

程序内嵌噜噜图集和图标。运行时无需 Python 或 Node.js。分发时请保留 `Lulu` 目录里的授权文件。自行构建的 EXE 没有代码签名。重新编译前先从托盘退出运行中的版本。

## 交互与隐私

- 左键拖动，双击调整大小和角度，右键或点击托盘图标打开菜单。
- 两侧肩膀固定，移动鼠标时右手弯肘握住鼠标，空闲时呼吸、眨眼和打盹。播放音乐时可自动戴耳机。抚摸和睡觉没有角色音效，键盘音效默认关闭。
- 默认开启按键气泡。录屏、直播或共享屏幕时，旁人可以看到键名。需要时可从右键菜单关闭。
- 程序使用 Windows 键鼠事件驱动动画。配置、当天击键次数和抚摸次数保存在当前用户的 `HKCU\Software\LuluPet`。不保存按键文字历史。识别到密码框时暂停按键显示，部分自绘输入框可能无法识别。
- 备用动画通过系统最近活动时间判断节奏，会过滤已知的鼠标操作，仍可能出现漏拍或误触发。备用动作不会计入敲键次数。

## 测试与开发

```powershell
.\_test.bat
.\_preview.bat
.\build_preview\render_preview.exe build_preview\keys.png skins\capybara.kurocat 270 240 keys
```

原生测试覆盖键帽文字、密码框暂停、气泡开关、备用节奏、按键状态、皮肤、声音与坐标映射。[开发说明](docs/DEVELOPMENT.md) 记录了动画预览、桌面联动验证及主要文件。

## 来源

Windows 版基于 [chanke17/KuroCat](https://github.com/chanke17/KuroCat) 改造，使用 [czy666chen/lulu](https://github.com/czy666chen/lulu) 的水豚图集。这个仓库独立维护 Windows 分支，保留部分原版设置和界面。详情见 [素材和许可证](NOTICE.md)。
