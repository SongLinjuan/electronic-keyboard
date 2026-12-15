function plotTask1Results(xSine, xHarmonic, xEq, fs, coeffs, selectedPreset, filePrefix, presets)
% 绘图模块：比较短时波形、归一化频谱及六种音效的FIR频率响应。
%PLOTTASK1RESULTS 生成时域、频域和FIR均衡器频率响应图。
if nargin < 7 || isempty(filePrefix), filePrefix = 'task1'; end
if nargin < 8 || isempty(presets)
    presets = {'POP','ROCK','JAZZ','COUNTRY','CLASSIC','BLUES'};
end

% 自动跳过开头静音段，找到第一个有信号的位置
sigMax = max(abs(xSine));
if sigMax > 1e-6
    startIdx = find(abs(xSine) > 0.01 * sigMax, 1, 'first');
else
    startIdx = 1;
end
if isempty(startIdx), startIdx = 1; end

% 图1：短时波形对比
nPlot = min(round(0.05 * fs), numel(xSine) - startIdx + 1);
segSine = xSine(startIdx:startIdx+nPlot-1);
segHarm = xHarmonic(startIdx:startIdx+nPlot-1);
segEq   = xEq(startIdx:startIdx+nPlot-1);
t = (0:nPlot-1) / fs;
fig1 = figure('Name', 'Task 1 - Waveform comparison', 'Color', 'w');
subplot(3,1,1);
plot(t, segSine, 'LineWidth', 1.0); grid on;
title('正弦基音（含包络）'); xlabel('时间 (s)'); ylabel('幅度');
subplot(3,1,2);
plot(t, segHarm, 'LineWidth', 1.0); grid on;
title('谐波叠加 + ADSR'); xlabel('时间 (s)'); ylabel('幅度');
subplot(3,1,3);
plot(t, segEq, 'LineWidth', 1.0); grid on;
title(['所选信号波形（', upper(selectedPreset), '）']); xlabel('时间 (s)'); ylabel('幅度');
saveas(fig1, [filePrefix '_waveform_comparison.png']);

% 图2：第一音符的幅度谱。谐波版本应出现基频及其整数倍附近的谱峰。
nSpec = min(round(0.30 * fs), numel(xSine) - startIdx + 1);
if nSpec < 16
    nSpec = min(numel(xSine) - startIdx + 1, 16);
end
w = 0.5 - 0.5*cos(2*pi*(0:nSpec-1)/max(1,nSpec-1));
nfft = 2^nextpow2(max(nSpec, 16));
segSineSpec = xSine(startIdx:startIdx+nSpec-1);
segHarmSpec = xHarmonic(startIdx:startIdx+nSpec-1);
S1 = abs(fft(segSineSpec.*w, nfft));
S2 = abs(fft(segHarmSpec.*w, nfft));
f = (0:floor(nfft/2)) * fs / nfft;
S1 = S1(1:numel(f));
S2 = S2(1:numel(f));
S1dB = 20*log10(S1/(max(S1)+eps) + 1e-8);
S2dB = 20*log10(S2/(max(S2)+eps) + 1e-8);
fig2 = figure('Name', 'Task 1 - Spectrum comparison', 'Color', 'w');
subplot(1,2,1);
plot(f, S1dB, 'LineWidth', 1.1); grid on;
xlim([0 min(8000, fs/2)]); ylim([-80 5]);
xlabel('频率 (Hz)'); ylabel('归一化幅度 (dB)');
title('正弦基音频谱');
subplot(1,2,2);
plot(f, S2dB, 'LineWidth', 1.1); grid on;
xlim([0 min(8000, fs/2)]); ylim([-80 5]);
xlabel('频率 (Hz)'); ylabel('归一化幅度 (dB)');
title('谐波叠加 + ADSR 频谱');
saveas(fig2, [filePrefix '_spectrum_comparison.png']);

% 图3：与DSP一致的6种音效预设的并联均衡器频率响应（数量与presets相同）。
nfftEq = 16384;
Hlow = fft(coeffs.low, nfftEq);
Hmid = fft(coeffs.mid, nfftEq);
Hhigh = fft(coeffs.high, nfftEq);
fEq = (0:nfftEq/2) * fs / nfftEq;
% 线性增益，与DSP端(KEY_DISPLAY)和applyFIREqualizer完全一致
gainTable = [0.00 1.41 0.00; ...   % POP
             1.41 0.00 1.41; ...   % ROCK
             1.55 0.89 0.00; ...   % JAZZ（低频:中频能量1.5:1）
             0.00 0.00 2.00; ...   % COUNTRY
             0.78 1.18 0.78; ...   % CLASSIC
             1.41 1.00 0.00];      % BLUES（低频:中频能量1:1）
if numel(presets) ~= size(gainTable, 1)
    error('presets 数量(%d)与增益表行数(%d)不一致。', numel(presets), size(gainTable, 1));
end
fig3 = figure('Name', 'Task 1 - FIR equalizer response', 'Color', 'w');
hold on;
% 统一实线，靠颜色区分各音效（JAZZ与BLUES参数已不同，曲线不再重合）
for k = 1:numel(presets)
    g = gainTable(k,:);
    H = g(1)*Hlow + g(2)*Hmid + g(3)*Hhigh;
    magDb = 20*log10(abs(H(1:nfftEq/2+1)) + 1e-6);
    plot(fEq, magDb, 'LineWidth', 1.6);
end
grid on; xlim([0 min(4000, fs/2)]);
xlabel('频率 (Hz)'); ylabel('增益 (dB)');
title(sprintf('三频段线性相位FIR均衡器频率响应（所选：%s）', upper(selectedPreset)));
legend(presets, 'Location', 'best');
saveas(fig3, [filePrefix '_fir_response.png']);
end
