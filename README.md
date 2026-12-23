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

在标题界面按 Enter 进入第一间房。骨白色潜水者是玩家，青绿箭头指向鼠标。WASD 移动，鼠标瞄准，按住左键攻击，Q 切换剑和弓。单击右键沿移动方向翻滚，静止时朝鼠标翻滚。翻滚期间青绿外圈表示无敌，此时不能攻击。Esc 暂停或继续，点击窗口右上角 × 退出。

青绿剑光和箭矢来自玩家。双钳追击兵停下时，走出空心扇形，实心扇形表示挥击。触须射手的橙色双虚线跟踪你，变为连续双线后方向锁定，此时横移可躲开深色描边的实心橙红弹。普通敌人每次命中扣 10 点生命。受击时短暂闪白，白圈表示 0.5 秒受伤保护，期间可以反击。

前四层清场后战斗冻结，门上的眼睛闭合。按主键盘 1、2 或 3 领取一项随机强化，看到拱门后按 E 进入下一层。过层保留生命、武器、武器冷却和本局强化，回到房间中央并获得 0.75 秒保护。暂停时可查看当前属性。

强化可以跨层叠加。双武器伤害各 +5，当前和最大生命各 +20，移速 +25，剑半径 +20，弓每次多射 1 箭，翻滚冷却减少 0.15 秒（最低 0.6 秒）。胜败后按 Enter 重开会清空强化。

楼层与强化数值见 `src/Balance.h`。调试时可将 `Room game;` 改为 `Room game{123};`，在同一构建环境下复现抽取顺序。

第 5 层的眼形守塔者有 360 点生命，每次命中造成 15 点伤害。橙红色空心长条内的箭头指示冲刺方向，锁定后有 0.8 秒可以横移，随后守塔者冲到墙边。瞳孔收缩时观察橙色射线，0.7 秒后会沿这些方向发射 8 枚慢弹。青色外圈表示守塔者正在停顿，约 1.2 秒后开始下一招。注意躲开仍在飞行的弹丸。

击败守塔者直接显示 VICTORY，生命归零显示 DEFEAT。两种结算界面均显示到达层数和累计击杀，按 Enter 从第 1 层满血重开，按 T 返回标题。仅 Debug 版标题页可以用 F5 直接挑战守塔者，初始没有强化。

Release 版可在配置成功后用 `& $cmake --build build --config Release --target nightmare` 构建，产物为 `build/Release/nightmare.exe`。

项目在 [third_party/raylib](third_party/raylib) 中保留了 [raylib 5.5 官方标签](https://github.com/raysan5/raylib/tree/5.5) 的源码和构建文件，未引入示例。CMake 直接从本地静态编译，无需联网。见 [raylib 许可证](third_party/raylib/LICENSE)。
