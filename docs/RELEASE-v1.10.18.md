## 轻览 1.10.18 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.18/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.18/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.18/LightView-1.10.18-source.zip)

- 在“设置”中新增“默认保存图片格式”，可选择 PNG、JPG、BMP、WebP 或 TIFF。初始值为 PNG，修改后立即生效，重启后保留。
- 截图、长截图和桌面贴图共用默认格式。另存为时可临时改用其他格式，不会改变下次保存的默认选项。
- 编辑本地图片、旋转或翻转后另存为，仍优先沿用原图格式。

## LightView 1.10.18 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.18/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.18/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.18/LightView-1.10.18-source.zip)

- Choose PNG, JPG, BMP, WebP or TIFF under Settings → Default image format. The initial default is PNG. Changes apply immediately and persist across restarts.
- Captures, scrolling captures and desktop pins use the same default. Pick another format in Save as for a single export without changing your preference.
- Edits, rotations and flips of local images still use the original format when available.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
