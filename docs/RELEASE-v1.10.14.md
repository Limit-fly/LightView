## 轻览 1.10.14 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.14/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.14/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.14/LightView-1.10.14-source.zip)

- 左上角的文件名后显示当前序号和文件夹内的图片总数，例如“样图 1.png（3/20）”。切图或增删图片时自动刷新。
- 鼠标移入时，底部显示旋转工具栏。可向左或向右旋转 90°，拖动滑块预览，或输入精确到 0.1° 的角度。
- 点击保存图标，将旋转后的整张图片另存为 PNG 副本。原文件保持不变，切换图片时旋转角度复位。

## LightView 1.10.14 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.14/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.14/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.14/LightView-1.10.14-source.zip)

- The filename now includes the current position and folder total, for example “Sample 1.png (3/20)”. The count follows navigation and folder changes.
- Hover to show the rotation bar at the bottom. Turn left or right by 90°, drag the slider for a live preview or enter an angle to the nearest 0.1°.
- Use the save icon to export the entire rotated image as a PNG copy. The original stays unchanged. Switching images resets the angle.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
