## 轻览 1.10.9 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.9/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.9/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.9/LightView-1.10.9-source.zip)

- 预览按钮移到右上角、最小化按钮左侧，与右侧缩略图同侧。
- 鼠标移到按钮上，立即显示「显示预览」或「隐藏预览」。悬停在缩略图上可查看文件名，移开后文字自动隐藏。
- 窗口贴近屏幕右侧时，预览会避开上方按钮，保持看图区域大小和位置不变。

## LightView 1.10.9 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.9/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.9/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.9/LightView-1.10.9-source.zip)

- The preview button is now next to Minimize in the upper right, on the same side as the thumbnails.
- Hover over the button to see Show previews or Hide previews immediately. Hover over a thumbnail to see its filename. Move away to hide the text.
- Near the right edge of the screen, thumbnails stay clear of the controls without moving or resizing the viewer.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
