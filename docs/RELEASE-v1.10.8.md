## 轻览 1.10.8 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.8/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.8/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.8/LightView-1.10.8-source.zip)

- 首次看图时窗口宽、高各占桌面可用宽度、高度的约三分之二。切图时窗口和按钮保持原位，拖动边缘或手柄即可调整大小。
- 点击主图左上角的「显示预览」，即可在右侧查看当前文件夹的竖排缩略图。再次点击即可隐藏。
- 在透明预览区滚动浏览，点击缩略图切换主图。在主图上滚动仍可缩放。
- 紫色轮廓标出当前图片。用左右键切图时预览自动跟随，缩略图按需加载。

## LightView 1.10.8 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.8/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.8/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.8/LightView-1.10.8-source.zip)

- Start at two thirds of the usable desktop width and height. Switching images keeps the window and buttons in place. Drag an edge or grip to resize.
- Click Show previews in the upper left to see a vertical strip of folder thumbnails on the right. Click again to hide it.
- Scroll over the transparent strip to browse. Click a thumbnail to open it. Scroll over the main image to zoom.
- A purple outline follows the current image as you navigate with the arrow keys. Thumbnails load on demand.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
