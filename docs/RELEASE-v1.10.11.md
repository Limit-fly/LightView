## 轻览 1.10.11 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.11/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.11/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.11/LightView-1.10.11-source.zip)

- 打开图片后，后台预加载上一张和下一张。点击左右箭头或按方向键可直接显示已准备好的大图。
- 连续切图时优先显示最后选中的图片。加载期间保留当前画面，切换后仍可查看和编辑原图。
- 相邻大图缓存设有大小上限，隐藏窗口时释放。

## LightView 1.10.11 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.11/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.11/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.11/LightView-1.10.11-source.zip)

- LightView preloads the previous and next images in the background. Both arrow buttons and keyboard shortcuts use the prepared images.
- Rapid navigation follows your latest choice. The current image stays visible while loading. Zoom and edit still use the full original.
- The neighboring image cache has a size limit and clears when you hide the viewer.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
