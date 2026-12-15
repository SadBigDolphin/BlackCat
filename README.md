# Black Cat

Melancholy Dolphin · Windows x64 · VST3 / Standalone · v0.1.1

[下载 Windows VST3 和独立版](https://github.com/SadBigDolphin/BlackCat/releases/tag/v0.1.1) · [使用说明与构建步骤](effect_plugins/BlackCat/README.md)

这款受 RAT 启发的吉他失真效果器提供 Distortion、Filter 和 Volume 三个旋钮，支持 4x 和 8x 过采样。转动 Distortion，音色从轻微过载走向高增益失真，黑猫也从闭嘴微笑变成炸毛。猫咪张嘴后，嘴型会跟随拨弦力度变化。

## 从源码构建

将 JUCE 放在本仓库根目录的 `JUCE/` 中，确保存在 `JUCE/CMakeLists.txt`。本版本使用 JUCE 9.0.7、Visual Studio 2026 x64 和 CMake 构建。打开 PowerShell 并在仓库根目录运行以下命令。

```powershell
./Enter-DevShell.ps1
$b = "effect_plugins/BlackCat/build"
cmake -S . -B $b -G "Visual Studio 18 2026" -A x64
cmake --build $b --config Release --target BlackCat_VST3 BlackCat_Standalone --parallel 1 -- /nr:false
```

按照使用说明中的测试步骤，可以生成干声与三档失真的对比音频，以及不同失真强度下的黑猫界面预览。
