## 轻览 1.10.19 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.19/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.19/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.19/LightView-1.10.19-source.zip)

- 在“设置”中选中 JPG 或 WebP 后，拖动“图片保存质量”滑动条即可调整默认质量。两种格式共用此值，初始为 90%，范围为 1% 至 100%。
- 截图、长截图、桌面贴图、编辑图片和旋转翻转后另存为时，可以单独调整本次保存质量。临时调整不会修改默认值。
- 选择 PNG、BMP 或 TIFF 时，另存为窗口会隐藏质量滑动条，这些格式的保存方式保持不变。

## LightView 1.10.19 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.19/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.19/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.19/LightView-1.10.19-source.zip)

- Select JPG or WebP in Settings to enable the Image quality slider. Both formats share a default of 90%, adjustable from 1% to 100%.
- Adjust quality for a single export in Save as without changing your default. This works for captures, scrolling captures, desktop pins, edits, rotations and flips.
- Save as hides the slider for PNG, BMP and TIFF. These formats are unaffected.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
