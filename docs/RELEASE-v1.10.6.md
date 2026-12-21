## 轻览 1.10.6 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.6/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.6/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.6/LightView-1.10.6-source.zip)

- 点击“后台下载”收起更新窗口，继续看图、编辑和截图。
- 右键托盘图标选择“查看下载进度”，可检查进度、暂停或继续下载。
- 下载校验完成后，选择“立即安装”或“稍后安装”。截图或编辑结束后才会弹出提示。
- 勾选“不再提示更新，仅手动检查”可关闭所有版本的自动提醒。仍可从设置或关于手动检查。

**升级提示**  本次升级由旧版完成。安装 1.10.6 后，后续更新可以在后台下载，确认后才安装并重启。

## LightView 1.10.6 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.6/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.6/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.6/LightView-1.10.6-source.zip)

- Choose Run in background to keep viewing, editing and capturing images during a download.
- Right-click the tray icon and choose Download progress to check, pause or resume a transfer.
- After verification, choose Install now or Later. The prompt waits until you finish capturing or editing.
- Select Only check for updates manually to disable all automatic update reminders. Manual checks remain available in Settings and About.

**Upgrade tip**  Your current version handles this upgrade. Starting with 1.10.6, future updates can download in the background and wait for confirmation before installation and restart.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
