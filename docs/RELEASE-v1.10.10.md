## 轻览 1.10.10 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.10/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.10/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.10/LightView-1.10.10-source.zip)

- 当前图片直接生成缩略图，首屏其余图片在后台并行准备，打开预览更快。
- 滚动时优先加载可见图片，沿滚动方向预读附近几张，避免一次解码整个文件夹。
- 收起再展开可复用内存缓存。切换文件夹后，上一文件夹的加载结果不会混入新列表。

## LightView 1.10.10 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.10/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.10/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.10/LightView-1.10.10-source.zip)

- The preview strip reuses the current image and prepares the first screen of thumbnails in parallel.
- Visible images take priority. LightView reads a few images ahead as you scroll without decoding the entire folder.
- Reopening the strip reuses thumbnails in memory. Switching folders discards results from the previous folder.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
