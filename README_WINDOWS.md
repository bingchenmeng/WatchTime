# WatchTime Windows 构建说明

在 Windows 电脑上双击 `build-windows-watchtime.bat`，或在开发者命令提示符中运行它。

需要预先安装：

- Visual Studio 2022 Build Tools（Desktop development with C++）
- CMake
- Rust MSVC toolchain
- Node.js LTS
- WebView2 Runtime
- vcpkg 中的 Drogon、SQLite、JsonCpp 依赖

构建成功后，安装包会复制到：

```text
D:\桌面\WatchTime\
```

正式软件的数据目录为：

```text
%APPDATA%\com.icedream.watchtime\
```

旧数据迁移：先备份旧数据库，再将 `watch_time.db` 复制到上述目录。不要覆盖未备份的数据库。
