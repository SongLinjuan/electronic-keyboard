# 基于 DSP 的简易电子琴

基于 TMS320F28335 的电子琴系统：3×3 矩阵键盘弹奏、LCD1602 显示、AIC23 音频输出，DSP 端用 DDS 查表合成乐音并叠加谐波与 ADSR 包络，支持三声部同时发声、七种调式切换、四首简谱乐曲自动播放，以及基于线性相位 FIR 的八种均衡音效。另附 MATLAB 仿真工程，完成简谱到频率/时长的映射、乐音合成与音效验证。

仓库仅含代码，不含课程设计报告。

## 软硬件平台

- 主控：TMS320F28335（150 MHz，浮点 fpu32），片内 RAM 调试
- 开发环境：CCS 7.4 + TI C2000 编译器 16.9.6.LTS；MATLAB（仿真部分）
- 外设：3×3 矩阵键盘、LCD1602、TLV320AIC23B 音频 Codec（I2C 配置 + McBSP-A 数据传输）、XDS100v1 仿真器
- 采样：AIC23 主模式、DSP 格式、16 位立体声、48 kHz

## 目录结构

```
ccs/KEY_DISPLAY/            CCS 工程
├── KEY_DIAPLAY.C           主程序：初始化、键盘轮询、LCD 刷新、音频发送中断
├── piano_audio.c/.h        三声部 DDS + 谐波 + ADSR 合成
├── piano_tables.h          正弦表、相位增量表、谐波权重
├── piano_frequency.h       七种调式的音名频率表
├── music_player.c/.h       乐曲播放、节拍换算、控制切换淡入淡出
├── song_data.h             四首乐曲的事件表与曲目信息
├── audio_effects.c/.h      实时 FIR 均衡器
├── eq_coefficients.h       八种音效的均衡系数
├── app_controls.c/.h       按键功能分配与控制字
├── key_support.inc         键盘扫描、GPIO/I2C 初始化
├── keyboard_logic.h        鬼键判定与三音准入逻辑
├── AIC23.c / CODEC.h       Codec 寄存器配置
├── LCD1602.c               LCD 驱动
├── 28335_RAM_lnk.cmd       链接命令文件（RAM 调试）
├── targetConfigs/          仿真器配置 TMS320F28335.ccxml
├── vendor/                 TI 头文件与驱动源码
├── tests/                  主机离线测试（不参与 CCS 编译）
├── tools/export_task3.py   CSV 简谱 → song_data.h
└── validation/             离线验证结论与数据来源

matlab/                     仿真工程
├── main.m                  交互入口：选曲、调式、速度、音效
├── ScoreData.m             乐谱读取校验与音高换算
├── synthesizeSong.m        节拍→采样点、合成、ADSR
├── applyFIREqualizer.m     并联三频段 FIR 均衡器
├── AudioOutput.m           幅度缩放与限幅
├── plotTask1Results.m      波形/频谱/频响绘图
├── batchGenerateAllKeys.m  四曲 × 七调批量导出
├── runProjectChecks.m      项目自检
├── score_transcriptions/   简谱事件表 CSV 与元数据
└── scores/                 简谱图片
```

## 任务一：MATLAB 仿真

- `ScoreData.m` 读取 `score_transcriptions` 下的 CSV 与 `metadata.json`，按调式主音 + 大调音级半音偏移 + 八度偏移算出 MIDI 号，再用十二平均律公式得到频率。
- `synthesizeSong.m` 把拍数换算成采样点（用累计边界取整避免逐音误差累积），生成正弦基音与六次谐波叠加两种版本，并施加 ADSR 包络；同音延音合并为一段包络。
- `applyFIREqualizer.m` 用窗函数法设计两个低通原型，相减构造低/中/高三个线性相位 FIR 支路，按预设增益加权求和，实现六种音效。
- 运行 `main.m` 输出 WAV、音符表 CSV 和三张分析图到 `matlab/results/`；`runProjectChecks.m` 为自检脚本。

## 任务二：DSP 手动电子琴

- 逐列高阻扫描 + 软件消抖读取矩阵键盘；无逐键二极管的矩阵存在鬼键，用矩形判据检测歧义组合并提示，最多同时接受三个音级。
- 每个声部独立 DDS 相位累加器查正弦表（含线性插值），叠加六次谐波，独立 ADSR 包络；换音与松键都走释放段，避免爆破声。
- 音频发送与下一帧合成全部放在 McBSP 发送中断里，主循环只做键盘扫描和 LCD 刷新，显示延时不会打断音频供数。
- LCD1602 显示当前调式、音级数量、简谱音级以及对应的实际音名与八度；按键 8 循环换调，按键 9 切换手动/播放模式。

## 任务三：乐曲播放与音效

- `song_data.h` 由 CSV 经 `tools/export_task3.py` 生成：每个事件记录相对主音的半音偏移、节拍码和延音标志，四首乐曲的速度与调式在 `Songs` 中给出；运行时不依赖上位机。
- 节拍到采样数用整数除法并把余数留到下一事件，整曲累计误差不超过半个采样点；同音延音不重置相位与包络。
- 均衡器为 128 阶线性相位 FIR，系数奇对称，运算量约为直接卷积的一半；八种预设只改变三个子带的增益，群延时一致。
- 播放模式下按键负责上/下一首、播放暂停、停止、音效循环、重播与换调；切歌或切音效时先淡出再切换，避免硬切换噪声。

## 编译与运行

CCS：

1. 将 `ccs/KEY_DISPLAY` 整个目录复制到纯英文路径，`File → Import → CCS Projects` 导入。
2. 工程已配置器件 F28335、编译器 16.9.6.LTS、fpu32、`28335_RAM_lnk.cmd`，头文件路径指向 `vendor/`。
3. `Clean` 后 `Build`，连接 XDS100v1 下载运行。程序在 RAM 中运行，掉电需重新下载；播放时不要打断点或单步。

MATLAB：

```matlab
cd matlab
main                  % 交互式生成并播放
batchGenerateAllKeys  % 批量导出
runProjectChecks      % 自检
```

更新乐曲数据：修改 CSV 后在 CCS 工程目录执行 `python tools/export_task3.py --source <MATLAB 根目录>` 重新生成 `song_data.h`（需 Python 与 NumPy）。

## 说明与限制

- 矩阵键盘无逐键隔离二极管，无法保证任意三键组合可辨识，演示三声部建议用同一行或 1、3、5。
- MATLAB 仿真采样率为 44.1 kHz，DSP 端为 48 kHz，两端滤波器系数按各自采样率设计，未做重采样。
- MATLAB 主流程导出六种音效，DSP 端扩展为八种（增加直通与 DANCE）。
- 八种音效共用统一输入余量，播放模式可能比手动模式略轻。
- `validation/` 只保留验证结论与数据来源，参考音频未入库。
