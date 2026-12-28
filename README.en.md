<div align="center">

<img src="app.png" width="84" alt="LightView icon">

# LightView

**View images, capture scrolling pages and pin screenshots on Windows.**

[简体中文](README.md) · **English**

[Download the portable x64 app](https://github.com/Limit-fly/LightView/releases/latest/download/LightView-win64.zip) · [Release notes and checksums](https://github.com/Limit-fly/LightView/releases/latest) · [User guide](docs/Guide.txt)

</div>

<p align="center"><img src="docs/images/viewer.png" width="720" alt="LightView showing a photo with navigation controls"></p>

## Viewing area and folder previews

LightView decodes the previous and next images in the background and prepares copies fitted to the viewer. Click either arrow or use the arrow keys to switch to a ready image immediately. When browsing faster than decoding, the last image stays visible until the requested one is ready. Hiding the viewer releases the neighboring images.

The viewer starts at about two thirds of the usable desktop width and height. Images fit the window without changing its size, position or controls, even when opening files from another folder. Drag an edge or corner to resize. The lower-right grip preserves the current window proportions.

Hover over the preview button just left of Minimize in the upper right. **Show previews** or **Hide previews** appears immediately. Click to toggle the transparent thumbnail strip on the right.

Hover over a thumbnail to see its filename. Move away to hide the text. Scroll over the strip to browse and click a thumbnail to open it. A purple outline marks the current image. Scrolling over the main image still zooms.

LightView reuses the open image and prepares the first screen of thumbnails in the background. Once the strip opens, visible images come first, followed by a few near the scroll position. Reopening the strip reuses thumbnails in memory without decoding the entire folder.

## Get started

1. Extract the entire `LightView-win64.zip` archive. Keep the DLLs, plugins and licenses together. Run `LightView.exe`.
2. Drag in an image or press **Ctrl + O**. Use the arrow keys to browse the folder and scroll to zoom around the pointer.
3. Press **Ctrl + Shift + A** to select a screen area. Double-click inside to copy it, press **Ctrl + S** to choose a format and save, or **Ctrl + P** to pin it.

Before a manual upgrade, save any pins you need and quit the running version from the system tray. Launching another copy activates the existing window.

## Start in the tray and capture the screen

In **Settings**, select **Start in the tray when I sign in**. The next time you sign in to Windows, LightView runs in the tray with the viewer hidden. This option is off by default. Clear it to disable automatic startup. If you move the portable folder, enable it again from the new location.

Right-click the tray icon and choose **Capture screen**, or use your capture shortcut. The shortcut also works while Settings is open. Finish or cancel the capture to return to Settings. Click the tray icon to open the viewer.

## One-click updates and a single viewer

**Check for updates on startup** is on by default. Turn it off at the bottom of Settings. LightView checks GitHub once in the background and stays quiet if offline or up to date. Prompts wait until you finish capturing or editing.

Enable **Download updates in the background** in Settings to download new releases silently. After verification, review the version, size and release notes, then choose **Install now** or **Later**. This option is off by default. In manual-only mode, downloads can start when you check manually. Skipped versions never download automatically.

- With automatic downloads off, review the version, download size and release notes, then click **Update now** to start downloading. Select **Run in background** to continue viewing images and taking screenshots. Right-click the tray icon and select **Download progress** to return to the same transfer.
- When verification finishes, choose **Install now** to install and restart or **Later** to keep the verified package. The prompt waits until you finish capturing or editing. Reopen **Download progress** to install when ready.
- **Remind me later** waits until the next launch.
- Select **Don't remind me about this version** and dismiss the prompt to skip this version only. Later releases still trigger reminders.

- Select **Only check for updates manually** to turn off startup checks and reminders for all releases. Enable **Check for updates on startup** in Settings to restore them.

Open Settings (**Ctrl + ,**) or About (**F1**) and select **Check for updates** to see skipped versions manually. Starting with 1.10.2, LightView downloads the portable ZIP from GitHub, verifies its size and SHA-256 and waits for your confirmation. It then extracts the files, quits, replaces the app in place and restarts. The application folder must be writable.

Starting with 1.10.5, the download window shows bytes transferred, total size, percentage, speed and estimated time remaining. Select **Pause download** to stop. Select **Resume download** from the progress window. After restarting, check for the same update to resume. Interrupted transfers retry automatically up to five times. If needed, select **Retry** to continue. LightView saves progress in the `updates` folder next to the executable. The new version removes its download and the empty folder on startup.

- Preferences, shortcuts, the save folder and associations are retained. LightView temporarily stores the current image path and pins under your user profile for restoration, then removes the session file. Images and settings stay local.
- Verification or extraction errors leave the current app running. If a locked file prevents replacement, LightView attempts to restore and restart the previous version.
- Only one viewer runs per Windows user session. Opening LightView again brings the existing window forward. Files opened in Explorer go to that window.
- **Upgrading from 1.10.1 or earlier** requires one manual installation. Save your pins, quit from the tray, extract the entire ZIP and start 1.10.2. Older builds do not include the installer.

[1.10.19 release notes](docs/RELEASE-v1.10.19.md) · [1.10.18 release notes](docs/RELEASE-v1.10.18.md) · [1.10.17 release notes](docs/RELEASE-v1.10.17.md) · [1.10.16 release notes](docs/RELEASE-v1.10.16.md) · [1.10.15 release notes](docs/RELEASE-v1.10.15.md) · [1.10.14 release notes](docs/RELEASE-v1.10.14.md) · [1.10.13 release notes](docs/RELEASE-v1.10.13.md) · [1.10.12 release notes](docs/RELEASE-v1.10.12.md) · [1.10.11 release notes](docs/RELEASE-v1.10.11.md) · [1.10.10 release notes](docs/RELEASE-v1.10.10.md) · [1.10.9 release notes](docs/RELEASE-v1.10.9.md) · [1.10.8 release notes](docs/RELEASE-v1.10.8.md) · [1.10.7 release notes](docs/RELEASE-v1.10.7.md) · [1.10.6 release notes](docs/RELEASE-v1.10.6.md) · [1.10.5 release notes](docs/RELEASE-v1.10.5.md) · [1.10.4 release notes](docs/RELEASE-v1.10.4.md) · [1.10.3 release notes](docs/RELEASE-v1.10.3.md) · [1.10.2 release notes](docs/RELEASE-v1.10.2.md) · [1.10.1 release notes](docs/RELEASE-v1.10.1.md#lightview-1101--english) · [1.10.0 release notes](docs/RELEASE-v1.10.0.md#lightview-1100--english)

## Viewing and language

Hover to see the filename, position and folder total in the upper left, for example “Sample 1.png (3/20)”. Move away to hide the name and controls.

Use the bottom arrows to rotate left or right by 90°. Drag the slider for a live preview, or type an angle to the nearest 0.1° and press Enter. In narrow windows, use the angle field. Enter 0 to clear only the rotation.

Flip horizontally to swap left and right, or vertically to swap top and bottom in the current view. Active buttons are highlighted. Click again to undo a flip. Use Reset rotation and flips or switch images to restore the original orientation.

Click the save icon on the bottom toolbar. In Save image as, use Image format to choose PNG, JPG, BMP, WebP or TIFF. The original format is selected by default. Read-only formats fall back to PNG. Changing formats updates the filename extension.

The copy includes the entire rotated or flipped image and leaves the original untouched. PNG, WebP and TIFF preserve transparency. JPG and BMP use white for transparent areas.

 Right-click the image and choose **Image info** for dimensions, file details, zoom and shortcuts.

- Drag any edge or corner to expand the view. The lower-right grip scales the window proportionally. Press **0** to fit the image.
- In **Settings → Language**, choose System, Chinese or English. The change takes effect immediately. File names, paths, volume labels and image content stay unchanged. Press **Ctrl + ,** and select the rightmost language button to switch to English.
- Choose whether closing the window should ask, hide to the tray or quit. Use **Settings** to change your choice.

## Scrolling capture

Select the scrolling content with the capture shortcut and press **J**. Scroll slowly inside the selection, keeping some overlap between views. Press **Esc** to stop stitching and return to the editor.

![Scrolling capture with a stitched preview](docs/images/long-overlay.png)

If the views no longer match, scroll back to the previous content and continue slowly. Avoid animations, floating ads and separately scrolling sidebars. Captures are limited to 30,000 pixels in height and a 192 MiB stitching canvas.

## Annotate and pin

![The floating toolbar and three arrow styles](docs/images/capture.png)

| Task | How |
| --- | --- |
| Edit a local image | Right-click and choose Edit or press **Ctrl + E**. |
| Annotate | Draw rectangles, ellipses, arrows and lines. Add pen strokes, highlights, text, numbers or pixelation. |
| Draw a circle or square | Hold **Shift** while drawing an ellipse or rectangle. |
| Save captures, scrolling captures or edits | Press **Ctrl + S** to choose PNG, JPG, BMP, WebP or TIFF. Captures use your preferred format. Edits keep the source format when available. |
| Copy without closing the editor | Press **Ctrl + C**. To copy and finish a capture, double-click the selection or press **Enter**. |
| Pin to the desktop | Press **Ctrl + P**. Drag to move, scroll to zoom and double-click to close. |
| Edit a pin | Right-click and choose Edit again. Move or delete marks and click the checkmark to apply. |
| Save a pin | Right-click and choose Save or Save as. The file retains the original resolution at any display zoom. |

**Quitting closes all pins.** Both Save and Save as let you choose the format. Save keeps the last folder and base name and updates the extension to match your default. Save as suggests a new timestamped filename. Exporting flattens annotations. Dismissing a pin leaves saved files intact.

In **Settings → Default image format**, choose PNG, JPG, BMP, WebP or TIFF for captures, scrolling captures and desktop pins. The initial default is PNG. Your choice takes effect immediately and persists across restarts. Choosing another format in Save as applies only to that export.

Select JPG or WebP to enable **Image quality**. Both formats share a default of 90%. Drag the slider from 1% to 100%. Higher quality usually produces larger files. In Save as, adjust the slider for just that export. This setting does not affect PNG, BMP or TIFF.

## Settings and limits

- Right-click an image or the tray icon for Settings. Change the capture shortcut, default image format, save folder, close action or file associations. Drag the title or a blank area with the left mouse button to move a settings window.
- If the default capture shortcut is busy, LightView tries **Ctrl + Shift + Alt + A**. Settings shows the active shortcut. Capture remains available while the viewer is in the tray.
- Keep the program in a fixed location before confirming file associations in Windows Default apps.
- Supported formats include PNG, JPEG, BMP, WebP, TIFF and SVG. Animated images display a still frame.
- Images are processed locally. Preferences are stored in `%LOCALAPPDATA%\LightView\viewer.ini`.

## Build and license

Open [LightView.pro](LightView.pro) in Qt Creator with Qt 6.12.0 and MinGW 64-bit. For a command-line build, run `qmake ../LightView.pro` and `mingw32-make -j4` in a new build directory. Add `CONFIG+=checks` to qmake in a separate build directory to build the test runner. See the [build guide in Chinese](docs/DEVELOPMENT.md).

LightView is released under [GPL-3.0-only](LICENSE). Qt, MinGW and other bundled components retain [their own licenses](THIRD_PARTY.md). When reporting an [issue](https://github.com/Limit-fly/LightView/issues), include the app version, Windows version, display scaling and steps to reproduce. Remove personal details from screenshots.
