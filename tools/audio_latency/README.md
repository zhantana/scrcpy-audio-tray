# 手机到电脑音频端到端延迟测量

本工具用于比较手机本机播放与 Windows 电脑收到的转发播放之间的时间差。它不修改 scrcpy，也不从日志时间戳推算延迟。

## 原理与限制

- 在 Android 设备上播放本工具生成的确定性探测音频。
- 使用 scrcpy 的 --audio-dup 让手机本机继续播放，同时把播放音频转发到电脑。
- 用同一支麦克风、同一录音设备和同一采样时钟，同时录下手机扬声器与电脑扬声器。
- 分析程序对每段独特的扫频序列做归一化互相关，识别手机声和电脑声的到达位置，并计算两者的时间差。

此方法要求 Android 13 或更新版本，并且播放探测音频的播放器必须允许系统播放采集。部分应用会主动禁止播放采集。若录音中没有同时出现两路清晰的探测音，程序会拒绝给出结果。

这测量的是当前设备、传输方式、音频输出设备和房间声学环境下的端到端声学延迟，不是单独的编码器延迟。

## 1. 安装依赖并生成探测音频

建议使用 Python 3.11 或更新版本：

~~~powershell
python -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install -r tools/audio_latency/requirements.txt
python tools/audio_latency/generate_probe.py
~~~

生成文件：
- scrcpy-audio-probe.wav：约 34 秒的单声道探测音频；
- scrcpy-audio-probe.json：采样率、分段位置、随机种子和 WAV SHA-256。

不要编辑或重新压缩探测 WAV；每次重新生成后都应使用同一轮生成的 JSON manifest。

## 2. 传到手机并准备转发

~~~powershell
adb push scrcpy-audio-probe.wav /sdcard/Music/
scrcpy --audio-dup
~~~

如果只测音频链路，可以使用：

~~~powershell
scrcpy --audio-dup --no-video
~~~

如果要测音视频同时运行时的音频延迟，则不要加 --no-video。记录实际使用的 scrcpy 参数。

在手机上用允许播放采集的播放器播放 scrcpy-audio-probe.wav。保持手机扬声器有声音，同时确认电脑扬声器也能听到转发后的声音。

## 3. 同步录下两路声音

使用 Audacity 或其他录音工具：
- 录音开始时间要早于手机播放开始时间；
- 用同一个麦克风/录音设备同时收录手机扬声器和电脑扬声器；
- 保存为未压缩 WAV，建议 48 kHz；
- 不要使用耳机作为电脑播放输出，否则麦克风可能录不到电脑端声音；
- 固定手机、电脑扬声器和麦克风的位置；
- 关闭录音设备的自动增益、降噪和回声消除（如果可以）；
- 避免削波，确保两路声音都清晰可辨。

建议每种配置至少重复录制 5 次，并保持音量、摆位和录音设备不变。每次录音分别运行分析器，生成不同的 JSON 结果文件。

## 4. 分析录音

~~~powershell
python tools/audio_latency/analyze_recording.py --reference scrcpy-audio-probe.wav --recording recording.wav --manifest scrcpy-audio-probe.json --metadata test-metadata.json
~~~

可选参数：
- --channel mix：混合立体声通道；也可指定 0 或 1；
- --min-delay-ms 20 / --max-delay-ms 1000：预期延迟范围；
- --json、--csv：结果文件路径。

输出包括 median、p95、p99、p95-p50 jitter、每段到达时间、相关峰分数和被拒绝的分段。若有效分段不足，程序会报错而不是输出不可靠的数字。\n\n将至少 5 次测量的结果合并，获得更有意义的尾部统计：\n\n~~~powershell\npython tools/audio_latency/aggregate_results.py --inputs run1.json run2.json run3.json run4.json run5.json\n~~~\n\n聚合器会检查所有结果是否使用同一个探测 WAV，并输出合并后的 CSV/JSON。

## 5. 测试元数据

可参考 metadata.example.json。至少记录设备型号、Android 版本、Windows 版本、音频输出设备、USB/Wi-Fi 传输方式、scrcpy 版本、音频编码和缓冲参数。

## 解释结果

- median：本次录音中位端到端延迟；
- p95 / p99：较差尾部延迟；
- jitter：p95 - p50，反映本次测量的延迟波动范围；
- peak score：参考探测音与录音片段的归一化相关强度，较低时需要检查录音；
- phone arrival：本机扬声器声到达麦克风的时刻；
- PC arrival：电脑转发声音到达麦克风的时刻。

不要把一次测量当作普遍性能结论。必须在相同物理摆位、相同音量和相同参数下，对官方 scrcpy v5.1 与后续候选版本重复测量，并同时检查卡顿、静音填充和音频连续性。
