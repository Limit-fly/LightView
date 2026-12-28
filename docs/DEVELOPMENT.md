# 从源码构建轻览

[返回项目首页](../README.md) · [使用手册](使用说明.txt) · [第三方组件](../THIRD_PARTY.md)

## 环境

本版本在 Windows x64 上使用 Qt 6.12.0、MinGW-w64 GCC 13.1.0 和 C++17 构建。Qt 模块包括 Widgets、Network 和测试专用的 Test。部署时还需要 Qt SVG、图片格式插件和 Windows 平台插件。

项目使用 Windows API 实现全局热键、文件关联和屏幕采集。下列步骤针对 Windows 桌面版。Qt Creator 用户可打开 `LightView.pro`，选择匹配的 MinGW 64 位套件和 Release 构建。

## 命令行构建

打开配置好 Qt 和 MinGW 的 PowerShell，确认 `qmake --version`、`mingw32-make --version`、`g++ --version` 均能运行。以下命令从仓库根目录执行。

```powershell
New-Item -ItemType Directory -Force build | Out-Null
Push-Location build
qmake ../LightView.pro
mingw32-make -j4
Pop-Location
.\build\release\LightView.exe
```

若已有轻览在托盘运行，请先退出旧进程，以免命令唤回旧窗口。

勾选开机自启后，`startup.h` 会在当前用户的 `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` 下写入 `LightView`，命令为带引号的程序完整路径加 `--tray`。登录启动只显示托盘图标。重复传入此参数不会激活已有窗口。手动启动和打开图片仍可唤回窗口。取消勾选时只移除本副本对应的启动项。测试使用临时 INI 文件隔离启动项，通过 `tests/upgrade.ps1` 验证单实例和静默启动。

## 运行测试

```powershell
New-Item -ItemType Directory -Force checks | Out-Null
Push-Location checks
qmake ../LightView.pro CONFIG+=checks
mingw32-make -j4
.\release\ViewerChecks.exe
Pop-Location
```

不需要另行下载测试图片。测试在临时目录中生成带透明通道的横图、竖图和大尺寸 JPEG。界面快照写入运行测试的目录。Windows 测试会短暂显示窗口并注册、释放测试热键。请在空闲的桌面会话中运行。成功时进程退出码为 0，并输出 `PASS`。

如需验证复制结果，可在同一个 Qt 开发环境中使用独立剪贴板运行离屏测试。请确保 Qt 安装中包含 offscreen 平台插件。

```powershell
$previous = $env:QT_QPA_PLATFORM
Push-Location checks
try {
    $env:QT_QPA_PLATFORM = "offscreen"
    .\release\ViewerChecks.exe
} finally {
    $env:QT_QPA_PLATFORM = $previous
    Pop-Location
}
```

测试使用临时 INI 文件模拟文件关联。滚动截图使用测试程序绘制的页面，核对固定页眉、页脚、回滚、跳页、拼接后的像素和 BMP 输出。它不读取用户的实际桌面，也无法覆盖所有应用的滚动行为。

设置主窗口和子窗口使用 `SettingsDrag` 处理左键拖动。测试覆盖左键拖动、单击按钮、右键不移动窗口、输入框和文件夹列表保留选择操作，并检查松开后的鼠标捕获及父窗口位置。默认保存位置、打开图片和另存为均使用 Qt 文件对话框，以便统一显示语言。

## 双语界面

轻览后续所有改动和新增功能都要同时提供简体中文与英语。开发约定见项目根目录的 AGENTS.md。默认读取系统界面语言，中文使用简体中文，其他语言使用英语。配置项 `ui/language` 的值 0、1、2 分别表示跟随系统、简体中文、英语。

`language.h` 提供 `uiText`、`Caption` 和常驻窗口的更新机制。Qt 标准控件使用嵌入资源的 `qtbase_zh_CN.qm`，更换 Qt 版本时一并核对翻译文件。文件选择器只在侧栏快捷位置模型修改显示标签。禁止修改真实文件系统模型中的名称。

分别运行 `ViewerChecks.exe` 和 `ViewerChecks.exe --english`。测试中会切换语言、核对已打开的菜单和设置、选择“我的电脑”、检查位置栏与实际目录，并验证切换后保留文件名和路径。

## 源码导读

| 文件 | 职责 |
| --- | --- |
| [language.h](../language.h) | 界面语言、Qt 翻译资源和侧栏固定位置 |
| [main.cpp](../main.cpp) | 应用入口、单实例和本地进程间通信 |
| [instance.h](../instance.h) | Windows 互斥锁、重复启动和进程间转交 |
| [install.h](../install.h) | 解压、文件白名单、替换、回滚和重启 |
| [session.h](../session.h) | 更新时暂存和恢复当前图片与可编辑贴图 |
| [updater.h](../updater.h) | 手动查询 GitHub 正式版、下载、校验与错误提示 |
| [viewer.h](../viewer.h) | 加载图片、同目录浏览、窗口边缘调整、缩放、托盘和配置 |
| [previews.h](../previews.h) | 透明预览窗、滚轮与选图、按可见范围异步解码和缓存缩略图 |
| [navigation.h](../navigation.h) | 相邻图片解码、文件变更检查、按窗口尺寸缩放和缓存上限 |
| [design.h](../design.h) | 图标、圆角控件、菜单、设置与关闭弹窗 |
| [imageinfo.h](../imageinfo.h) | 图片详情和等比缩放手柄 |
| [editor.h](../editor.h) | 选区、悬浮工具条、编辑历史、复制和导出 |
| [marks.h](../marks.h) | 标注数据、绘制与命中检测 |
| [imagecopy.h](../imagecopy.h) | 旋转、翻转、截图、编辑和贴图共用的格式选择、扩展名同步与原子写入 |
| [pin.h](../pin.h) | 置顶贴图、再次编辑、缩放及文件保存 |
| [scrollshot.h](../scrollshot.h) | 滚动区域采集、行特征匹配、拼接和预览 |
| [capturekey.h](../capturekey.h) | 全局快捷键、按键冲突处理和设置 |
| [associations.h](../associations.h) | 文件类型注册与默认应用设置 |
| [tests.h](../tests.h) | 界面交互、文件读写、图像像素和回归测试 |

## 预览性能测试

运行 `ViewerChecks.exe --navigation-benchmark` 测量大图切换。测试在临时目录生成 5 张 6000 × 4000 的 JPEG 和 PNG，交替使用按钮和键盘切换 8 次，每次切换前留出 1.2 秒预加载。分别记录输入处理返回和目标图就绪时间，不含桌面合成和显示器刷新。

同目录浏览最多并行处理两个大图任务。相邻缓存的每个位置最多保留 256 MiB 的原始像素和适配图，超限时等用户选中后再按需加载。切换目录或隐藏窗口后丢弃旧任务结果。切换前检查文件大小和修改时间。预览条的缩略图缓存独立维护。

运行 `ViewerChecks.exe --preview-benchmark`。程序在临时目录内生成 48 张交替排列的 3840 × 2160 PNG 和 JPEG 测试图，每屏显示 6 张。分别在打开主图后立即展开和等待 500 毫秒再展开，记录第一张、整屏、重新展开和预读 450 毫秒后滚动 3 行的缩略图数据就绪时间。结果以毫秒计，不包含桌面合成与显示器刷新。测试不依赖外部图片，也不以固定耗时判定通过。

预览只缓存内存中的小图，常规上限为 64 张。首屏预热延迟 65 毫秒开始，展开后沿滚动方向最多预读 8 张。每次有任务结束时按当前可见范围重新选择工作。目录刷新时使旧结果失效。

## 原位安装与单实例测试

程序使用 Qt 6.12.0 的私有 `QZipReader`，构建时需要对应的 Qt Core 私有头文件。部署时请保持 Qt 运行库版本与构建套件一致。归档根目录必须与 `install.h` 的文件白名单一致。不要增加外层目录或单独的目录条目。生成归档后用测试程序实际解压并核对清单。未来改变包结构时，要先发布兼容新旧结构的过渡版本。

主程序先取得当前用户会话的命名互斥锁，再注册仅限当前用户的本地通信服务。重复启动时转交文件名并等待确认。更新助手在单独的暂存目录中启动，核对父进程路径，取得安装锁并等待原进程退出。它为有变化的文件制作备份，逐个提交替换。写入失败或新版启动失败时尝试回滚，回滚失败时保留备份。设置不属于安装包。贴图的可编辑内容和图片路径通过用户配置目录内的临时会话交接。

在独立测试目录里准备 `ViewerChecks.exe`、同套件运行库、`Qt6Test.dll` 及 `platforms/qoffscreen.dll`。以下测试使用临时配置以及程序副本，保留独立的测试目录供核对。

```powershell
./tests/upgrade.ps1 -Portable ./portable -Checks ./checks/staging/ViewerChecks.exe
./checks/staging/ViewerChecks.exe --unpack-test ./LightView-win64.zip 1.10.17
```

## 发布更新

默认在启动时异步查询一次，`updates/checkOnStartup` 控制开关，`updates/skippedVersion` 记录跳过的版本。自动重启不重复检查。手动查询不受这些选项限制。只有确认更新后才会下载软件包。查询地址为 `https://github.com/Limit-fly/LightView/releases/latest/download/LightView-update.json`。软件按数字比较三段版本号，并从同一仓库的精确版本标签下载 ZIP。不要复用或覆盖已经发布的版本。下载大小上限为 256 MiB。

每次发布时同步修改工程和程序版本、两种语言的说明、第三方说明及发行记录。把 `tls/qschannelbackend.dll` 随包部署，在没有 Qt 开发环境的机器上检查 HTTPS。用下面的命令生成版本文件。新建草稿，上传免安装包、源码包、版本文件和校验清单，核对后发布为最新正式版。

```powershell
$version = (Get-Item portable/LightView.exe).VersionInfo.ProductVersion -replace '\.0$', ''
./tools/new-update-manifest.ps1 -Version $version -Archive ./LightView-win64.zip
```

PowerShell 7 脚本从 `docs/RELEASE-v版本号.md` 的简体中文和 English 两节提取以 `- ` 开头的更新条目，分别写入 `notes.zh_CN` 与 `notes.en`。使用 UTF-8 编码，版本文件总大小不得超过 16 KiB。软件仅以纯文本显示当前语言的内容。旧格式没有更新说明时，仍可检查、下载和安装。

“不再提示更新，仅手动检查”和“启动时自动检查更新”共用同一设置项 `updates/checkOnStartup`，勾选状态相反。手动检查不受该设置影响。从 1.10.6 起，主窗口持有独立的 UpdateDialog，启动提醒、设置、关于和托盘共用同一个下载任务。后台下载退出前台对话框的事件循环，传输和重试计时器继续运行。校验完成进入 Ready 状态，截图、编辑或拖动时推迟显示提示。只有用户点击“立即安装”才进入 Preparing 并调用安装流程。回归测试覆盖后台看图、截图、切换语言、托盘重开、稍后安装及显式确认。

1.10.7 在设置中新增 `updates/autoDownload`，默认关闭。启动探测和手动检查均通过 UpdateDialog 判断下载策略。自动检查会忽略跳过的版本，手动检查可以展示该版本，但不会自动下载它。探测窗口只读取版本信息。主窗口持有的任务负责下载和校验，在 Ready 状态显示版本号和对应语言的更新内容。托盘启动时同样可以静默下载。自动下载不触发安装。

1.10.5 开始在程序目录的 `updates` 子目录保留按版本和 SHA-256 命名的部分下载。续传前重新计算已有数据的摘要，向原始发布地址发送 Range 请求。仅在 206 响应范围完全匹配时追加。收到完整 200 时重写，收到 416 时清空并限次重试。下载 60 秒无数据或遇到临时网络故障时，默认按 2、4、8、16、32 秒重试。服务端给出更长的秒数时遵循 Retry-After，超过 5 分钟转手动重试。速度基于最近约 5 秒的流量，每半秒刷新。只在整包大小和摘要匹配时安装。新版启动后清理自身版本及更早版本的下载文件，保留其他文件。

ViewerChecks 使用本机回环服务模拟中断和不同的 HTTP 响应，核对请求偏移、重试上限、手动恢复和清理。常规回归测试使用模拟数据，检查开关、延后、跳过、手动检查、双语更新内容、离线静默、暂停下载和校验失败。发布后可单独运行 `ViewerChecks.exe --live-update`，临时模拟旧版本并下载 GitHub 上的正式版进行核验。也可在命令末尾加上当前已发布安装包的路径，用校验通过的本地文件模拟下载中断，再从 GitHub 续传末尾的 128 KiB。该测试仅写入临时目录。

## 制作免安装包

在仓库根目录执行以下命令，使用全新的输出目录。部署工具应与构建所用的 Qt 套件匹配。

```powershell
New-Item -ItemType Directory portable | Out-Null
Copy-Item build/release/LightView.exe portable/
windeployqt --release --no-translations --no-opengl-sw --no-system-d3d-compiler --exclude-plugins qpdf,qdirect2d,qminimal,qoffscreen,qnetworklistmanager,qopensslbackend,qcertonlybackend portable/LightView.exe
Copy-Item qt.conf,LICENSE,THIRD_PARTY.md,docs/使用说明.txt,docs/Guide.txt portable/
New-Item -ItemType Directory portable/docs | Out-Null
Copy-Item docs/DEVELOPMENT.md portable/docs/
Copy-Item licenses portable/ -Recurse
[IO.Compression.ZipFile]::CreateFromDirectory((Resolve-Path portable).Path, (Join-Path (Get-Location) 'LightView-win64.zip'))
Get-FileHash LightView-win64.zip -Algorithm SHA256
```

发布前用解压后的目录测试打开图片、截图和托盘操作。更换 Qt 或编译器版本时，同步核对 [组件来源和许可文件](../THIRD_PARTY.md)。不要将本地配置、个人图片、测试输出或构建目录提交到仓库。
