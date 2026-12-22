## 轻览 1.10.15 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.15/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.15/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.15/LightView-1.10.15-source.zip)

- 底部工具栏新增水平翻转和垂直翻转。按当前画面左右或上下翻转，再次点击同一按钮即可取消。
- 点击复位按钮可同时清除旋转和两种翻转，恢复原始角度和方向。切换图片也会自动复位。
- 点击保存图标可将旋转、翻转后的完整图片另存为 PNG 副本，保留透明区域和原文件。

## LightView 1.10.15 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.15/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.15/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.15/LightView-1.10.15-source.zip)

- Flip the current view horizontally or vertically from the bottom toolbar. Click the same button again to undo that flip.
- Reset rotation and flips in one click to restore the original orientation. Switching images also resets the view.
- Use the save icon to export the full image with rotation and flips applied. The PNG copy keeps transparency and leaves the original file untouched.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
