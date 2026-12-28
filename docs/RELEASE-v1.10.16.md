## 轻览 1.10.16 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.16/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.16/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.16/LightView-1.10.16-source.zip)

- 旋转或翻转后，点击底部保存图标即可在“图片另存为”窗口选择 PNG、JPG、BMP、WebP 或 TIFF。
- 默认沿用原图格式。原格式不支持写入时，自动选用 PNG。更改格式时文件名的扩展名同步更新。
- PNG、WebP 和 TIFF 可保留透明区域。保存为 JPG 或 BMP 时，透明区域填充白色。原图保持不变。

## LightView 1.10.16 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.16/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.16/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.16/LightView-1.10.16-source.zip)

- After rotating or flipping an image, use Save image as on the bottom toolbar to choose PNG, JPG, BMP, WebP or TIFF.
- The original format is selected by default. Read-only formats fall back to PNG. Changing formats updates the filename extension.
- PNG, WebP and TIFF preserve transparency. JPG and BMP use a white background for transparent areas. The original file stays unchanged.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
