## 轻览 1.10.0 · 简体中文

[下载 Windows x64 免安装包](https://github.com/Limit-fly/LightView/releases/download/v1.10.0/LightView-win64.zip) · [中文说明](https://github.com/Limit-fly/LightView/blob/v1.10.0/README.md) · [源码包](https://github.com/Limit-fly/LightView/releases/download/v1.10.0/LightView-1.10.0-source.zip)

与上一个公开版本 1.9.0 相比，本次更新包括以下改动。

- 设置中增加界面语言。默认跟随系统，也可以手动选择简体中文或英语，切换后立即生效。
- 看图、截图、编辑、贴图、托盘菜单和提示信息支持双语。打开图片、另存为和默认保存位置共用圆角文件选择器。
- 修复中文界面中“我的电脑、桌面、图片、文档”仍显示英文的问题。文件名、路径、卷标和标注内容保持原样。
- 设置及其子窗口可按住鼠标左键拖动。输入框和文件列表保留原来的选择操作。

升级前请保存需要保留的贴图，从托盘退出旧版。完整解压到独立目录，运行 `LightView.exe`。配置沿用原来的设置。移动目录后，如需关联图片格式，请重新应用并在 Windows 中确认。

## LightView 1.10.0 · English

[Download for Windows x64](https://github.com/Limit-fly/LightView/releases/download/v1.10.0/LightView-win64.zip) · [English guide](https://github.com/Limit-fly/LightView/blob/v1.10.0/README.en.md) · [Source archive](https://github.com/Limit-fly/LightView/releases/download/v1.10.0/LightView-1.10.0-source.zip)

Changes since the previous public release, 1.9.0, include the following.

- Choose System, Chinese or English in Settings. The interface updates immediately and remembers the choice.
- The viewer, capture and editing tools, pins, tray menus and messages now support both languages. Open, Save as and Default save folder share a rounded file picker.
- Fixed English shortcut labels appearing in the Chinese file picker. File names, paths, volume labels and annotations remain unchanged.
- Drag settings windows and their dialogs with the left mouse button. Text fields and file lists retain their normal selection gestures.

Save any pins you need and quit the old version from the tray. Extract the entire archive to a separate folder and run `LightView.exe`. Your preferences carry over. If you move the app, reapply any file associations and confirm them in Windows.

### 校验下载文件 / Verify downloads

用 PowerShell 计算文件的 SHA-256，与本页的 `SHA256SUMS.txt` 核对。Compare the following result with the corresponding entry in `SHA256SUMS.txt`.

```powershell
Get-FileHash .\LightView-win64.zip -Algorithm SHA256
```
