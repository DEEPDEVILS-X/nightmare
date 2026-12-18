# nightmare

Windows x64 · C++17 · Visual Studio 2022（使用 C++ 的桌面开发，含 CMake 和 Windows SDK）。

在 PowerShell 中构建并启动。项目放在其他位置时请修改第一行。

```powershell
Set-Location -LiteralPath 'C:\PROJECT\C++\nightmare' -ErrorAction Stop
$cmake = 'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
& $cmake -S . -B build -G 'Visual Studio 17 2022' -A x64
if ($LASTEXITCODE -eq 0) {
    & $cmake --build build --config Debug --target nightmare
    if ($LASTEXITCODE -eq 0) { & '.\build\Debug\nightmare.exe' }
}
```

窗口大小为 1280×720。深色背景上显示 NIGHTMARE，眼睛约每 3.5 秒眨一次。点击右上角 × 或按 Esc 退出。

Release 版可在配置成功后用 `& $cmake --build build --config Release --target nightmare` 构建，产物为 `build/Release/nightmare.exe`。

项目在 [third_party/raylib](third_party/raylib) 中保留了 [raylib 5.5 官方标签](https://github.com/raysan5/raylib/tree/5.5) 的源码和构建文件，未引入示例。CMake 直接从本地静态编译，无需联网。见 [raylib 许可证](third_party/raylib/LICENSE)。
