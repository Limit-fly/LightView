## 轻览 1.10.17 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.17/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.17/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.17/LightView-1.10.17-source.zip)

- 截图、长截图和编辑图片时，点击“另存为”或按 Ctrl + S，即可选择 PNG、JPG、BMP、WebP 或 TIFF。
- 右键桌面贴图，选择“保存”或“另存为”都能更改格式。“保存”会带出上次的路径和格式，“另存为”会提供新的文件名。
- 截图默认选用 PNG，编辑图片优先沿用原格式。切换格式会同步更新扩展名。JPG 和 BMP 会将透明区域填充为白色。

## LightView 1.10.17 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.17/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.17/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.17/LightView-1.10.17-source.zip)

- Choose PNG, JPG, BMP, WebP or TIFF with Save as or Ctrl + S when saving a capture, scrolling capture or edited image.
- Right-click a desktop pin to choose a format with either Save or Save as. Save recalls the last path and format. Save as suggests a fresh filename.
- Captures default to PNG. Edits keep the source format when available. The filename extension follows the selected format. JPG and BMP fill transparent areas with white.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
