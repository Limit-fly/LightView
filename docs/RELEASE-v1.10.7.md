## 轻览 1.10.7 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.7/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.7/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.7/LightView-1.10.7-source.zip)

- 设置新增“自动后台下载更新”，默认关闭。开启后发现新版会静默下载，托盘启动时也能使用。
- 校验完成后再显示新版本号、大小和更新内容，选择“立即安装”或“稍后安装”。
- 仅手动检查时，启动不联网。手动检查仍使用下载偏好，跳过的版本不会自动下载。

**升级提示**  由当前版本完成本次升级。安装 1.10.7 后，可在设置中开启自动后台下载。

## LightView 1.10.7 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.7/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.7/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.7/LightView-1.10.7-source.zip)

- Enable Download updates in the background in Settings to download silently, including when starting in the tray. Off by default.
- After verification, review the new version, size and release notes, then choose Install now or Later.
- Manual-only mode still skips startup checks. Manual checks use your download preference. Skipped releases never download automatically.

**Upgrade tip**  Your current version handles this upgrade. Enable automatic background downloads in Settings after installing 1.10.7.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
