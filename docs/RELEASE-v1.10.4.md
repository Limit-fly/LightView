## 轻览 1.10.4 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.4/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.4/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.4/LightView-1.10.4-source.zip)

- 在设置中勾选“开机自动启动并隐藏到托盘”，登录 Windows 后即可使用截图快捷键。默认关闭。
- 右键托盘图标选择“截图”，无需打开主窗口。
- 修复设置窗口打开时快捷键无法截图的问题。截图结束后，可继续之前的设置。

**从 1.10.2 或 1.10.3 升级**，请打开“设置 → 检查更新”，确认安装即可。更早的版本请保存贴图，从托盘退出旧版，完整解压免安装包后运行 `LightView.exe`。

## LightView 1.10.4 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.4/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.4/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.4/LightView-1.10.4-source.zip)

- Select “Start in the tray when I sign in” in Settings to use capture shortcuts after signing in to Windows. Off by default.
- Right-click the tray icon and choose “Capture screen” without opening the viewer.
- Fixed the capture shortcut while Settings is open. Finish or cancel a capture to return to your settings.

**Upgrading from 1.10.2 or 1.10.3?** Open Settings → Check for updates and confirm installation. On older builds, save your pins, quit from the tray, extract the entire portable ZIP and run `LightView.exe`.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
