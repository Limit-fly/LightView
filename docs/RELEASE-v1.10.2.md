## 轻览 1.10.2 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.2/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.2/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.2/LightView-1.10.2-source.zip)

- 在设置或关于中选择 **检查更新 → 更新**。从本版开始，后续版本会自动下载、校验和解压，退出旧版后原位替换并重新启动，无需手动解压。
- 保留语言、快捷键、默认保存位置、关闭方式及其他设置。自动更新重启时恢复当前图片和桌面贴图，保留贴图上的可编辑标注。
- 同一用户会话只运行一个看图实例。再次启动时唤醒原窗口并转交要打开的图片。安装期间会阻止重复启动。
- 校验失败时保留正在运行的版本。替换失败时尝试恢复旧版。请将程序放在有写入权限的目录中。

**从 1.10.1 或更早版本首次升级**，由于旧版没有自动安装模块，仍需手动安装一次。

手动升级前请保存需要保留的贴图，从托盘退出旧版。完整解压到独立目录，运行 `LightView.exe`。配置沿用原来的设置。移动目录后，如需关联图片格式，请重新应用并在 Windows 中确认。

## LightView 1.10.2 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.2/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.2/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.2/LightView-1.10.2-source.zip)

- Select **Check for updates → Update** in Settings or About. Starting with this build, future updates download, verify and extract automatically. LightView then quits, replaces the app in place and restarts.
- Language, shortcut, default save location, close action and other preferences are preserved. Automatic restarts restore the current image and pinned screenshots with editable annotations.
- One viewer runs per Windows user session. Subsequent launches activate the existing window and forward the image path. An installation lock prevents overlapping launches.
- Failed verification leaves the current app running. Failed replacement triggers a rollback attempt. Keep the app in a writable folder.

**Upgrading from 1.10.1 or earlier** requires one manual installation because those versions do not include the installer.

For this manual upgrade, save any pins you need and quit the old version from the tray. Extract the entire archive to a separate folder and run `LightView.exe`. Your preferences carry over. If you move the app, reapply any file associations and confirm them in Windows.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
