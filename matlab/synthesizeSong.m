function [xSine, xHarmonic, noteInfo] = synthesizeSong(song, keyName, bpm, fs)
% 输入乐谱、目标大调、每分钟拍数和采样率；输出两种音频行向量及音符信息。
% 合成模块：根据简谱与速度分配采样点，生成正弦基音及六次谐波叠加音频。

if nargin < 4 || isempty(fs), fs = 44100; end
if nargin < 3 || isempty(bpm), bpm = song.defaultTempo; end
if nargin < 2 || isempty(keyName), keyName = song.sourceKey; end
keyName = upper(strtrim(keyName));

if ~isscalar(bpm) || ~isfinite(bpm) || bpm <= 0
    error('bpm must be a positive finite number.');
end
if ~isscalar(fs) || ~isfinite(fs) || fs <= 0
    error('fs must be a positive finite number.');
end
if numel(song.degrees) ~= numel(song.beats) || numel(song.degrees) ~= numel(song.octaves)
    error('degrees, beats, and octaves must have the same number of elements.');
end
if any(song.beats <= 0)
    error('All event durations must be positive.');
end

beatSeconds = 60 / bpm;
numNotes = numel(song.degrees);
durationSec = song.beats * beatSeconds;
% 累计时长统一取整，避免每个音符单独取整造成累计误差。
sampleEdges = round([0 cumsum(durationSec)] * fs);
sampleCounts = diff(sampleEdges);
assert(all(sampleCounts>0),'An event is shorter than one sample.');
totalSamples = sampleEdges(end);
xSine = zeros(1, totalSamples);
xHarmonic = zeros(1, totalSamples);

frequencyHz = zeros(1, numNotes);
midiNumber = NaN(1, numNotes);
noteNames = cell(1, numNotes);
startTimeSec = zeros(1, numNotes);
harmonicNumbers = [1 2 3 4 5 6];
harmonicAmplitudes = [1.00 0.35 0.18 0.08 0.05 0.03];
harmonicAmplitudes = harmonicAmplitudes / sum(harmonicAmplitudes);

ties=false(1,numNotes);
if isfield(song,'tieNext'), ties=song.tieNext; end
for k = 1:numNotes
    degree = song.degrees(k);
    octaveShift = song.octaves(k);
    startTimeSec(k) = sampleEdges(k) / fs;

    [f0, midi, name] = ScoreData.frequency(degree, octaveShift, keyName);
    frequencyHz(k) = f0;
    midiNumber(k) = midi;
    noteNames{k} = name;

end
% 延音连接的同音事件连续合成，共用一个包络，避免中间重新起音。
k=1;
while k<=numNotes
    last=k;
    while ties(last)
        assert(last<numNotes && frequencyHz(last)>0 && frequencyHz(last)==frequencyHz(last+1));
        last=last+1;
    end
    nSamples=sampleEdges(last+1)-sampleEdges(k);
    t=(0:nSamples-1)/fs; f0=frequencyHz(k);
    if f0 == 0
        noteSine = zeros(1, nSamples);
        noteHarmonic = zeros(1, nSamples);
    else
        base = sin(2*pi*f0*t);
        rich = zeros(1, nSamples);
        for h = 1:numel(harmonicNumbers)
            if harmonicNumbers(h)*f0>=.48*fs, continue; end
            rich = rich + harmonicAmplitudes(h) * ...
                sin(2*pi*harmonicNumbers(h)*f0*t);
        end
        env = makeADSR(nSamples, fs);
        noteSine = base .* env;
        noteHarmonic = rich .* env;
    end

    indices=sampleEdges(k)+1:sampleEdges(last+1);
    xSine(indices) = noteSine;
    xHarmonic(indices) = noteHarmonic;
    k=last+1;
end

noteInfo.degree = song.degrees;
noteInfo.octaveShift = song.octaves;
noteInfo.noteName = noteNames;
noteInfo.midiNumber = midiNumber;
noteInfo.frequencyHz = frequencyHz;
noteInfo.beats = song.beats;
noteInfo.durationSec = durationSec;
noteInfo.startTimeSec = startTimeSec;
noteInfo.keyName = keyName;
noteInfo.bpm = bpm;
noteInfo.fs = fs;
noteInfo.totalDurationSec = totalSamples / fs;
noteInfo.sampleCounts = sampleCounts;
noteInfo.tieNext = ties;
if isfield(song,'bar'), noteInfo.bar=song.bar; end
if isfield(song,'reviewStatus'), noteInfo.reviewStatus=song.reviewStatus; end
end

function env = makeADSR(nSamples, fs)
% 生成起音、衰减、持续、释音包络；正弦版本也使用包络以减轻突变杂音。
if nSamples <= 3
    env = linspace(0, 0, nSamples);
    return;
end

% 常规包络：起音20毫秒、衰减60毫秒、释音50毫秒；短音按比例缩短。
attackN = max(1, round(0.020 * fs));
decayN = max(1, round(0.060 * fs));
releaseN = max(1, round(0.050 * fs));
if attackN + decayN + releaseN >= nSamples
    % 常规包络：起音20毫秒、衰减60毫秒、释音50毫秒；短音按比例缩短。
attackN = max(1, floor(0.15 * nSamples));
    decayN = max(1, floor(0.20 * nSamples));
    releaseN = max(1, floor(0.15 * nSamples));
end
while attackN + decayN + releaseN >= nSamples
    if attackN > 1
        attackN = attackN - 1;
    elseif decayN > 1
        decayN = decayN - 1;
    else
        releaseN = max(1, releaseN - 1);
        if releaseN == 1 && attackN + decayN + releaseN >= nSamples
            break;
        end
    end
end
sustainN = max(0, nSamples - attackN - decayN - releaseN);
env = [linspace(0, 1, attackN), ...
       linspace(1, 0.72, decayN), ...
       0.72 * ones(1, sustainN), ...
       linspace(0.72, 0, releaseN)];
if numel(env) < nSamples
    env(end+1:nSamples) = 0;
elseif numel(env) > nSamples
    env = env(1:nSamples);
end
env(1)=0; env(end)=0;
end
