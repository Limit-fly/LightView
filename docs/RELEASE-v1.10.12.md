## 轻览 1.10.12 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.12/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.12/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.12/LightView-1.10.12-source.zip)

- 修复 Windows 发出结束会话请求后，如果后续通知没有到达，托盘菜单能弹出却无法点击的问题。
- 从托盘恢复窗口或双击图片后，鼠标和键盘可继续操作图片。已有设置保持不变。

## LightView 1.10.12 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.12/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.12/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.12/LightView-1.10.12-source.zip)

- Fixed a Windows issue where the tray menu could open but ignore clicks if a session-end request arrived without a follow-up notification.
- Mouse and keyboard controls remain available when you restore the viewer from the tray or double-click an image. Your settings are preserved.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
