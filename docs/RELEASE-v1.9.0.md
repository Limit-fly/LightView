轻览是一款 Windows x64 看图与截图工具。解压 **[LightView-win64.zip](https://github.com/Limit-fly/LightView/releases/download/v1.9.0/LightView-win64.zip)** 后运行 `LightView.exe`，请保留解压目录中的 DLL 和插件。

## 本版变化

- 看图时移除左上角悬浮信息栏。右键选择“关于图片”，可查看尺寸、路径、格式、缩放比例和快捷键。
- 关闭窗口时可以勾选“记住我的选择”。之后关闭会直接退出或隐藏到托盘。进入“设置 → 关闭主窗口时”可恢复每次询问。

## 快速上手

- 打开图片后，按方向键切图，滚轮缩放，拖动四边或四角调整看图区域。
- 按 `Ctrl + Shift + A` 框选，双击选区复制。若快捷键冲突，请查看托盘提示或设置。
- 框选后按 `J`，在选区内缓慢向下滚动。按 `Esc` 结束长截图并继续编辑。
- 按 `Ctrl + P` 把选区钉到桌面。右键贴图可保存或再次编辑。退出软件前请保存要保留的贴图。

## 下载与验证

- **LightView-win64.zip** 包含 Windows x64 程序、运行库、使用说明及许可文件。
- **Source code (zip / tar.gz)** 为 GitHub 从本版本标签生成的源码包，内含 qmake 项目和测试。
- **SHA256SUMS.txt** 提供免安装包的校验值。在 PowerShell 运行 `Get-FileHash .\LightView-win64.zip -Algorithm SHA256` 后比对。

[完整使用手册](https://github.com/Limit-fly/LightView/blob/v1.9.0/docs/使用说明.txt) · [源码与构建](https://github.com/Limit-fly/LightView/blob/v1.9.0/docs/DEVELOPMENT.md) · [GPL-3.0-only](https://github.com/Limit-fly/LightView/blob/v1.9.0/LICENSE)
