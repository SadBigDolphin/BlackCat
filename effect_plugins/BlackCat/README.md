# Black Cat

Melancholy Dolphin · v0.1.1 · Windows x64 · VST3 / Standalone

Black Cat 是一款受 RAT 启发的高增益吉他失真效果器。低增益保留拨弦变化，中段强调中高频颗粒，高增益逐渐加入非对称削波和第二级饱和。它没有内置音箱、箱体或噪声门，建议接在吉他 DI 和音箱、箱体模拟器之间。

## 试用

- 独立版可直接运行 `Black Cat.exe`。在音频设置中选择声卡和吉他输入，用耳机监听。确认输入路由后再关闭默认的输入静音。
- 使用 VST3 时，将整个 `Black Cat.vst3` 文件夹复制到 `C:\Program Files\Common Files\VST3\`，在宿主中重新扫描效果器。在 FL Studio 中将它加载到吉他所在的 Mixer 插槽。
- 先调低监听音量。将鼠标移到旋钮上可看百分比，双击恢复默认值。拖动窗口角落可等比缩放。
- Distortion 在 26% 及以下时，猫咪保持闭嘴微笑。旋钮调高后，嘴巴逐渐张开，下巴和嘴型开始跟随输入电平变化。
- 踩下金属开关切换旁通。红灯亮表示效果开启，猫闭眼、红灯灭表示旁通。4x 与 8x 按钮选择过采样倍率。两档与旁通均补偿到 65 个采样点的延迟，在 48 kHz 下约为 1.35 ms。
- 试听文件 `BlackCat.wav` 中，每三秒重复同一段合成拨弦。四段依次为干声、12%、45%、94% 失真，已按电平调整，未经过音箱或箱体模拟。该文件只用于音色比较。

| 旋钮 | 默认 | 调节方向 |
| --- | --- | --- |
| Distortion | 45% | 顺时针增加失真，收紧低频，黑猫从微笑逐渐炸毛 |
| Filter | 50% | 顺时针削减高频，逆时针更明亮 |
| Volume | 50% | 顺时针提高输出，0% 静音，旁通不受影响 |

## FL Studio Python

参数清单见 [parameters.json](parameters.json)。常规插件使用无需安装脚本。若要接入 MIDI 控制器，把 `FLStudio\BlackCat` 整个文件夹复制到 FL Studio 用户数据目录中的 `Settings\Hardware\`，在 MIDI Settings 中为对应输入选择 Black Cat。脚本运行于 [FL Studio MIDI Scripting](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/midi_scripting.htm) 环境。

| 绝对值 CC | 参数 ID | 动作 |
| --- | --- | --- |
| 20 | distortion | 0–127 映射 0–100% |
| 21 | filter | 数值越大越暗 |
| 22 | volume | 0–127 映射 0–100% |
| 23 | bypass | 0–63 开启效果，64–127 旁通 |
| 24 | oversampling | 0–63 为 4x，64–127 为 8x |

脚本在当前选中的混音器轨道上匹配插件原名。只有一个 Black Cat 时自动定位。有多个时可在脚本顶部把 `SLOT` 改为指定插槽序号（首个插槽为 0）。目标缺失或不唯一时跳过写入，保留 MIDI 事件。也可以在脚本回调里指定轨道和插槽。

```python
set_normalized("distortion", 0.8, track=5, slot=0)
value = get_normalized("filter", track=5, slot=0)
```

脚本经过模拟接口测试，实际 FL Studio 和硬件联调尚未完成。联调时检查宿主报告的名称、五个参数的双向读写、自动化回放、窗口重开和工程恢复。

## 构建和复测

在工作区根目录用同一个 PowerShell 会话执行以下命令。启用测试会增加两个本地可执行文件。测试生成的界面图和试听文件位于 `build/checks`。

```powershell
./Enter-DevShell.ps1
$p = "effect_plugins/BlackCat"
$b = "$p/build"
cmake -S . -B $b -G "Visual Studio 18 2026" -A x64 -DBLACK_CAT_TESTS=ON
cmake --build $b --config Release --target BlackCat_VST3 BlackCat_Standalone BlackCatChecks BlackCatHost --parallel 1 -- /nr:false
$a = "$b/effect_plugins/BlackCat"
& "$a/Release/BlackCatChecks.exe" $p
& "$a/BlackCatHost_artefacts/Release/BlackCatHost.exe" "$a/BlackCat_artefacts/Release/VST3/Black Cat.vst3"
python "$p/Tests/test_controller.py"
```

`BlackCatChecks` 对照清单检查注册值和控件，比较不同分块方式的输出，测试反向滤波、静音与旁通。若更改滤波器或过采样实现，请重新核对延迟。 `BlackCatHost` 加载构建后的 VST3，检查宿主参数、状态恢复、采样率切换和单双声道处理。
