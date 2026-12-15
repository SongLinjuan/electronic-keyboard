function [y, coeffs, gainsDb] = applyFIREqualizer(x, fs, preset, order)
% 均衡模块：设计600/1500 Hz三频段FIR，并按预设线性增益合成输出。
%APPLYFIREQUALIZER 使用并联低、中、高频FIR子带实现预设均衡效果。
% 增益顺序为[低频, 中频, 高频]，为线性乘法增益，与DSP端(KEY_DISPLAY)完全一致。
% 分频点：600Hz / 1500Hz（与DSP端一致）。

if nargin < 4 || isempty(order), order = 256; end
if nargin < 3 || isempty(preset), preset = 'POP'; end
preset = upper(strtrim(preset));
coeffs = designFIREqualizer(fs, order);

switch preset
    case 'ORG'
        gains = [1.00 1.00 1.00];   % 纯直通
    case 'POP'
        gains = [0.00 1.41 0.00];   % 只有中频，高低频全切
    case 'ROCK'
        gains = [1.41 0.00 1.41];   % 只有高低频，中频全切
    case 'JAZZ'
        gains = [1.55 0.89 0.00];   % 高频全切，低频:中频能量比=1.5:1
    case 'COUNTRY'
        gains = [0.00 0.00 2.00];   % 只有高频
    case 'CLASSIC'
        gains = [0.78 1.18 0.78];   % 中频突出
    case 'BLUES'
        gains = [1.41 1.00 0.00];   % 高频全切，低频:中频能量比=1:1
    otherwise
        error('预设音效必须是POP、ROCK、JAZZ、COUNTRY、CLASSIC或BLUES。');
end
gainsDb = 20*log10(gains);   % 转dB，仅用于显示输出
x = x(:).';
% same卷积保留输入长度，并对齐奇数长度线性相位滤波器的中心。
lowBand = conv(x, coeffs.low, 'same');
midBand = conv(x, coeffs.mid, 'same');
highBand = conv(x, coeffs.high, 'same');
y = gains(1)*lowBand + gains(2)*midBand + gains(3)*highBand;
end

function coeffs = designFIREqualizer(fs, order)
%DESIGNFIREQUALIZER 设计并联三频段线性相位FIR均衡器。
% 低频：0-600 Hz；中频：600-1500 Hz；高频：1500 Hz以上。
% 分频点与DSP端(KEY_DISPLAY)一致。
% 采用窗函数法设计低通原型，再通过相减构造中、高频子带。

if nargin < 1 || isempty(fs), fs = 44100; end
if nargin < 2 || isempty(order), order = 128; end
if order < 2 || order ~= round(order)
    error('FIR阶数必须是大于等于2的整数。');
end
% 偶数阶对应奇数个系数，可构成I型线性相位FIR。
if mod(order, 2) ~= 0
    order = order + 1;
end
if fs <= 2 * 1500
    error('采样率必须大于3000 Hz，才能使用1500 Hz的分频点。');
end

bLow = lowpassWindowedSinc(600, fs, order);
bUpper = lowpassWindowedSinc(1500, fs, order);
delta = zeros(1, order + 1);
delta(order/2 + 1) = 1;

coeffs.low = bLow;
coeffs.mid = bUpper - bLow;
coeffs.high = delta - bUpper;
coeffs.order = order;
coeffs.fs = fs;
coeffs.cutoffLowHz = 600;
coeffs.cutoffHighHz = 1500;
end

function h = lowpassWindowedSinc(fc, fs, order)
% 理想低通冲激响应乘Hamming窗，并归一化直流增益。
n = 0:order;
center = order / 2;
m = n - center;
normalizedCutoff = fc / fs;
x = 2 * normalizedCutoff * m;
sincValues = ones(size(x));
nonzero = abs(x) > 1e-12;
sincValues(nonzero) = sin(pi*x(nonzero)) ./ (pi*x(nonzero));
hIdeal = 2 * normalizedCutoff * sincValues;
window = 0.54 - 0.46 * cos(2*pi*n/order);
h = hIdeal .* window;
h = h / sum(h);
end
