## 轻览 1.10.5 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.5/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.5/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.5/LightView-1.10.5-source.zip)

- 下载窗口实时显示进度、下载速度和预计剩余时间。
- 网络中断后自动续传，最多重试 5 次。暂停或重启轻览后也能继续下载。
- 下载文件保存在软件目录下的 updates 文件夹中，新版启动后自动清理。

**升级提示**  本次升级仍由旧版下载。若下载超时，请从上方下载完整免安装包，保存贴图并退出旧版后解压到原目录。安装 1.10.5 后，再下载后续版本即可使用断点续传。

## LightView 1.10.5 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.5/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.5/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.5/LightView-1.10.5-source.zip)

- See download progress, speed and estimated time remaining in real time.
- Interrupted downloads resume automatically with up to five retries. Resume after a pause or restart.
- Downloads stay in the updates folder next to the app. The new version cleans them up on startup.

**Upgrade tip**  Your current version handles this download. If it times out, download the complete portable ZIP above, save your pins, quit LightView and extract into the original folder. Resumable downloads apply to future updates from 1.10.5 onward.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
