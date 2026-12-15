% 交互入口：选择歌曲、调式、速度和播放音效，生成音频、音符表和分析图。

clear; clc; close all;
projectDir = fileparts(mfilename('fullpath'));
if isempty(projectDir), projectDir = pwd; end
cd(projectDir);
outputDir = fullfile(projectDir, 'results');
if ~exist(outputDir, 'dir'), mkdir(outputDir); end

songTags = {'dahai','qianqian','qingzang','tongzhuo'};
songNames = {'大海啊，故乡', ...
             '千千阙歌', ...
             '青藏高原', ...
             '同桌的你'};
validKeys = {'C','D','E','F','G','A','B'};
fs = 44100;
firOrder = 128;

fprintf('\n===============================================\n');
fprintf(' DSP Keyboard - Task 1 / Scheme 3\n');
fprintf(' Dynamic key mapping for four numbered scores\n');
fprintf('===============================================\n');
fprintf('Songs:\n');
for k = 1:numel(songTags)
    fprintf('  %d. %s\n', k, songNames{k});
end
songText = input('Select song number (1-4, or Q to quit): ', 's');
if isempty(songText) || strcmpi(strtrim(songText), 'q')
    fprintf('No song selected. Exit.\n');
    return;
end
songIndex = str2double(songText);
if ~isfinite(songIndex) || songIndex ~= round(songIndex) || songIndex < 1 || songIndex > 4
    error('Song selection must be an integer from 1 to 4.');
end
song = ScoreData.load(songTags{songIndex});

fprintf('\nSelected: %s\n', songNames{songIndex});
fprintf('Original score key: %s major; default tempo: %g BPM; meter: %s\n', ...
    song.sourceKey, song.defaultTempo, song.meterText);
keyName = upper(strtrim(input('Target major key C/D/E/F/G/A/B (Enter = original key): ', 's')));
if isempty(keyName), keyName = song.sourceKey; end
if ~any(strcmp(keyName, validKeys))
    error('Target key must be C, D, E, F, G, A, or B.');
end
bpmText = strtrim(input(sprintf('Tempo BPM (Enter = %g): ', song.defaultTempo), 's'));
if isempty(bpmText)
    bpm = song.defaultTempo;
else
    bpm = str2double(bpmText);
end
if ~isscalar(bpm) || ~isfinite(bpm) || bpm <= 0
    error('Tempo must be a positive number.');
end

[xSine, xHarmonic, noteInfo] = synthesizeSong(song, keyName, bpm, fs);
baseName = sprintf('%s_key_%s_bpm_%g', song.tag, keyName, bpm);
baseName = strrep(baseName, '.', 'p');

sineFile = fullfile(outputDir, [baseName '_sine.wav']);
harmonicFile = fullfile(outputDir, [baseName '_harmonics_adsr.wav']);


ScoreData.writeTable(fullfile(outputDir, [baseName '_note_table.csv']), noteInfo);

presets = {'POP','ROCK','JAZZ','COUNTRY','CLASSIC','BLUES'};
eqSignals = cell(size(presets));
coeffs = [];
for p = 1:numel(presets)
    [eqSignals{p}, coeffs, gainsDb] = applyFIREqualizer(xHarmonic,fs,presets{p},firOrder);
    eqFile = fullfile(outputDir, [baseName '_eq_' lower(presets{p}) '.wav']);

    fprintf('EQ %-4s gains [low mid high] = [%g %g %g] dB -> %s\n', ...
        presets{p}, gainsDb(1), gainsDb(2), gainsDb(3), eqFile);
end
% 所有音频统一衰减后再保存和播放，保持各音效的相对响度。
[xSine, xHarmonic, eqSignals, sharedGain] = AudioOutput.scaleVariants(xSine,xHarmonic,eqSignals);
audiowrite(sineFile, xSine(:), fs);
audiowrite(harmonicFile, xHarmonic(:), fs);
for p=1:numel(presets)
    eqFile=fullfile(outputDir,[baseName '_eq_' lower(presets{p}) '.wav']);
    audiowrite(eqFile,eqSignals{p}(:),fs);
end
fprintf('Shared output gain: %.6f\n',sharedGain);

fprintf('\nSynthesis complete.\n');
fprintf('Target key: %s major; tempo: %g BPM; sample rate: %d Hz\n', keyName, bpm, fs);
fprintf('Events: %d; generated duration: %.2f seconds\n', ...
    numel(noteInfo.degree), noteInfo.totalDurationSec);
fprintf('Frequency/timing table: %s\n', fullfile(outputDir, [baseName '_note_table.csv']));
fprintf('Output folder: %s\n', outputDir);

playText = input(['Playback: 1=sine, 2=neutral harmonics+ADSR, ' ...
                  '3=POP, 4=ROCK, 5=JAZZ, 6=COUNTRY, 7=CLASSIC, 8=BLUES (Enter=2): '], 's');
if isempty(playText), playChoice = 2; else, playChoice = str2double(playText); end
switch playChoice
    case 1
        sound(xSine, fs);
        selectedSignal = xSine; selectedName = 'Sine';
    case 2
        sound(xHarmonic, fs);
        selectedSignal = xHarmonic; selectedName = 'Neutral';
    case 3
        sound(eqSignals{1}, fs);   % POP
        selectedSignal = eqSignals{1}; selectedName = presets{1};
    case 4
        sound(eqSignals{2}, fs);   % ROCK
        selectedSignal = eqSignals{2}; selectedName = presets{2};
    case 5
        sound(eqSignals{3}, fs);   % JAZZ
        selectedSignal = eqSignals{3}; selectedName = presets{3};
    case 6
        sound(eqSignals{4}, fs);   % COUNTRY
        selectedSignal = eqSignals{4}; selectedName = presets{4};
    case 7
        sound(eqSignals{5}, fs);   % CLASSIC
        selectedSignal = eqSignals{5}; selectedName = presets{5};
    case 8
        sound(eqSignals{6}, fs);   % BLUES
        selectedSignal = eqSignals{6}; selectedName = presets{6};
    otherwise
        warning('Invalid playback selection; playback skipped.');
        selectedSignal = xHarmonic; selectedName = 'Neutral';
end
% 选完音效后统一画图（图1第三幅与Figure3标题显示所选音效）
plotTask1Results(xSine, xHarmonic, selectedSignal, fs, coeffs, selectedName, ...
    fullfile(outputDir, baseName), presets);
