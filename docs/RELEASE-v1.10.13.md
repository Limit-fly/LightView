## 轻览 1.10.13 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.13/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.13/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.13/LightView-1.10.13-source.zip)

- 鼠标移入看图窗口时，左上角显示当前图片的文件名和扩展名。移出窗口后，文件名和操作按钮一起隐藏。
- 切图时文件名同步更新。长文件名从中间省略，保留扩展名和原始大小写。缩小窗口时，预览提示会避开文件名。

## LightView 1.10.13 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.13/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.13/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.13/LightView-1.10.13-source.zip)

- Move the pointer over the viewer to see the current filename and extension in the upper left. Move away to hide the name and controls together.
- The name changes with the image. Long names are shortened in the middle to keep the extension and original capitalization visible. Preview hints move below the controls in narrow windows.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
