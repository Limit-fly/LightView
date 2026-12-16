# 组件与源码来源

轻览 LightView 1.9.0 自有源码采用 **GNU GPL v3.0 only**。许可全文见 [LICENSE](LICENSE)。对应版本的源代码、构建说明和测试见 [v1.9.0](https://github.com/Limit-fly/LightView/tree/v1.9.0)。

Windows x64 免安装包包含以下独立的动态链接库和插件。各组件保留原有的版权声明与许可。

| 组件 | 用途与对应源码 |
| --- | --- |
| Qt Base 6.12.0 | Core、Gui、Widgets、Network、Windows 平台插件及基础图片解码支持。[qtbase 源码](https://code.qt.io/cgit/qt/qtbase.git/tree/?id=025bdad181de241e81bf853c8a2d7bf3d19261a9) |
| Qt SVG 6.12.0 | SVG 显示与图标支持。[qtsvg 源码](https://code.qt.io/cgit/qt/qtsvg.git/tree/?id=883a58532078d003cefef0a549bfe9f885ce41f5) |
| Qt Image Formats 6.12.0 | TIFF、WebP 等图片插件。[qtimageformats 源码](https://code.qt.io/cgit/qt/qtimageformats.git/tree/?h=v6.12.0) |
| MinGW-w64 GCC 13.1.0 | libgcc、libstdc++、winpthreads。[GCC 源码](https://gcc.gnu.org/pub/gcc/releases/gcc-13.1.0/) · [MinGW-w64 源码](https://www.mingw-w64.org/) |

## 随附文件

- [Qt 许可说明](licenses/Qt-LICENSE.txt) 和 [GNU LGPL 第 3 版](licenses/COPYING3.LIB)。
- [GNU GPL 第 3 版](licenses/COPYING3) 和 [GCC 运行库例外条款](licenses/COPYING.RUNTIME)。
- [Qt 组件归属清单](licenses/Qt-attributions.json) 从构建套件中的 SPDX 清单提取，列出有关组件的版本、来源、许可标识和版权信息。部分条目由多个库共享。

发布包使用独立 DLL，未将 Qt 静态链接到主程序。可以在解压目录替换兼容的动态库，也可以按照[开发指南](https://github.com/Limit-fly/LightView/blob/v1.9.0/docs/DEVELOPMENT.md)重新构建。
