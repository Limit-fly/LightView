## 轻览 1.10.3 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.3/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.3/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.3/LightView-1.10.3-source.zip)

- 启动时在后台检查更新，可在设置中关闭。断网或没有新版本时不弹窗。
- 发现新版时显示版本号、下载大小和当前语言的更新内容。
- 点击“立即更新”自动安装并重启。选择“稍后提醒”会在下次启动时再提醒。
- 勾选“此版本不再提示”可以跳过当前版本。手动检查仍可安装。

**从 1.10.2 升级**，请打开“设置 → 检查更新”，点击“更新”。程序将自动安装、重启并恢复设置和贴图。更早的版本请保存贴图，从托盘退出旧版，完整解压免安装包后运行 `LightView.exe`。

## LightView 1.10.3 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.3/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.3/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.3/LightView-1.10.3-source.zip)

- Check for updates on startup. Disable this in Settings. No pop-up appears offline or when up to date.
- See the version, download size and release notes in your interface language.
- Choose Update now to install and restart, or Remind me later to wait until the next launch.
- Skip reminders for this version without disabling manual updates or future notifications.

**Upgrading from 1.10.2?** Open Settings → Check for updates and click Update. LightView will install, restart and restore settings and pins. On older builds, save your pins, quit from the tray, extract the entire portable ZIP and run `LightView.exe`.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
