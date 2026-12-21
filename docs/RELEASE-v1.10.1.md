## 轻览 1.10.1 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.1/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.1/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.1/LightView-1.10.1-source.zip)

- 新增“检查更新”。在设置或关于窗口中点击即可查看 GitHub 上的最新正式版。启动、看图和截图时不会自动检查。
- 发现新版本后，窗口显示版本号与下载大小。点击“更新”将免安装包保存到系统下载文件夹，可以取消或重试。下载后自动核对大小与 SHA-256，不覆盖同名文件。
- 下载成功后点击“打开文件夹”。软件不会自动安装、关闭当前程序或清除贴图。若无法连接，可点“版本说明”手动下载。
- 从 1.10.0 或更早版本升级，首次请使用上方的免安装包。

升级前请保存需要保留的贴图，从托盘退出旧版。完整解压到独立目录，运行 `LightView.exe`。配置沿用原来的设置。移动目录后，如需关联图片格式，请重新应用并在 Windows 中确认。

## LightView 1.10.1 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.1/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.1/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.1/LightView-1.10.1-source.zip)

- Click **Check for updates** in Settings or About to check the latest stable GitHub release. No automatic checks run at startup, while viewing or during capture.
- When a new version is available, review the version and size, then select **Update** to download the portable ZIP to Downloads. You can cancel or retry. LightView verifies the size and SHA-256 and keeps existing files intact.
- Click **Open folder** after verification. LightView does not install the update, exit or close your pins automatically. **Release notes** links to the manual download if the connection fails.
- Coming from 1.10.0 or earlier? Download the portable ZIP above for this first upgrade.

Save any pins you need and quit the old version from the tray. Extract the entire archive to a separate folder and run `LightView.exe`. Your preferences carry over. If you move the app, reapply any file associations and confirm them in Windows.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
