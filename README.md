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

在标题界面按 Enter 进入第一间房。WASD 移动，鼠标瞄准，按住左键攻击，Q 切换剑和弓。单击右键沿移动方向翻滚，静止时朝鼠标翻滚。翻滚期间金圈表示无敌，此时不能攻击。Esc 暂停或继续，点击窗口右上角 × 退出。

红色追击兵停下后，离开红色扇形即可躲避近战。紫色射手的橙线会跟踪你，变成红线后方向锁定，此时横移可躲开红弹。每次受伤扣 10 点生命，白圈表示 0.5 秒受伤保护，期间可以反击。

消灭两名敌人后显示 ROOM CLEARED，生命归零显示 DEFEAT。两种结算界面都可以按 Enter 满血重开本房间。

Release 版可在配置成功后用 `& $cmake --build build --config Release --target nightmare` 构建，产物为 `build/Release/nightmare.exe`。

项目在 [third_party/raylib](third_party/raylib) 中保留了 [raylib 5.5 官方标签](https://github.com/raysan5/raylib/tree/5.5) 的源码和构建文件，未引入示例。CMake 直接从本地静态编译，无需联网。见 [raylib 许可证](third_party/raylib/LICENSE)。
