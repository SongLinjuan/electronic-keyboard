function runProjectChecks()
% 项目自检：检查七种调式、四首歌曲、延音、时长及六种均衡预设。
% 不播放声音；CSV、参考音频和映射表保存到results目录。
testScheme3();
verifyKeyMapping();
verifyCorrectedScores();
% 当前均衡器采用600/1500 Hz分频，三路相加应还原中心单位冲激。
fs=44100; order=128;
presets={'ORG','POP','ROCK','JAZZ','COUNTRY','CLASSIC','BLUES'};
expected=[1 1 1;0 1.41 0;1.41 0 1.41;1.55 .89 0;0 0 2;.78 1.18 .78;1.41 1 0];
x=sin(2*pi*440*(0:4095)/fs);
for k=1:numel(presets)
    [y,c,g]=applyFIREqualizer(x,fs,presets{k},order);
    assert(c.cutoffLowHz==600 && c.cutoffHighHz==1500);
    h=[c.low;c.mid;c.high]; delta=zeros(1,order+1);delta(order/2+1)=1;
    assert(max(max(abs(h-fliplr(h))))<1e-12);
    assert(max(abs(sum(h,1)-delta))<1e-12);
    assert(max(abs(10.^(g/20)-expected(k,:)))<1e-12);
    assert(all(isfinite(y)) && numel(y)==numel(x));
    if k==1, assert(max(abs(y-x))<1e-12); end
end
[a,b,e,gain]=AudioOutput.scaleVariants(x,2*x,{3*x});
assert(max([abs(a) abs(b) abs(e{1})])<=.90000001);
assert(max(abs(b-2*a))<1e-12 && max(abs(e{1}-3*a))<1e-12 && gain>0);
assert(max(abs(AudioOutput.limit(2*x)))<=.99000001);
fprintf('PASS: 所有项目自检通过。\n');
end

function testScheme3()
% 检查典型音高及28种歌曲与调式组合。

[fC, mC, nC] = ScoreData.frequency(1, 0, 'C');
assert(abs(fC - 261.625565) < 0.02, 'C4 frequency mapping failed.');
assert(mC == 60 && strcmp(nC, 'C4'), 'C4 MIDI/name mapping failed.');
[fF, ~, nF] = ScoreData.frequency(1, 0, 'F');
assert(abs(fF - 349.228232) < 0.02 && strcmp(nF, 'F4'), 'F4 mapping failed.');
[fD3, ~, nD3] = ScoreData.frequency(3, 0, 'D');
assert(abs(fD3 - 369.994423) < 0.03 && strcmp(nD3, 'F#4'), 'D major degree 3 failed.');
[fRest, mRest, nRest] = ScoreData.frequency(0, 0, 'G');
assert(fRest == 0 && isnan(mRest) && strcmp(nRest, 'Rest'), 'Rest mapping failed.');

songTags = {'dahai','qianqian','qingzang','tongzhuo'};
keys = {'C','D','E','F','G','A','B'};
for s = 1:numel(songTags)
    song = ScoreData.load(songTags{s});
    assert(numel(song.degrees) == numel(song.beats), 'Degree/beat length mismatch.');
    assert(numel(song.degrees) == numel(song.octaves), 'Degree/octave length mismatch.');
    for k = 1:numel(keys)
        [xSine, xHarmonic, info] = synthesizeSong(song, keys{k}, song.defaultTempo, 8000);
        assert(~isempty(xSine) && numel(xSine) == numel(xHarmonic), 'Audio length mismatch.');
        assert(numel(info.frequencyHz) == numel(song.degrees), 'Note table length mismatch.');
    end
end
fprintf('PASS: mapping tests and all 28 song/key synthesis combinations passed.\n');
end

function verifyKeyMapping()
% 导出三个音区的频率表，并检查八度倍频关系。
projectDir=fileparts(mfilename('fullpath'));
outputDir=fullfile(projectDir,'results');
if ~exist(outputDir,'dir'),mkdir(outputDir);end
keys={'C','D','E','F','G','A','B'};
shifts=[-1 0 1];
labels={'低八度（下方一点）','中音（无上下点）','高八度（上方一点）'};
registers={'LOW','MIDDLE','HIGH'};
detail=cell(147,7);wide=cell(49,11);row=0;wrow=0;
fprintf('\n七种大调：低八度 / 中音 / 高八度频率表\n');
fprintf('八度偏移 -1=下方一点，0=无上下点，+1=上方一点；右侧附点不改变频率。\n');
for k=1:numel(keys)
    fprintf('\n========== %s major（%s大调）==========\n',keys{k},keys{k});
    freq=zeros(3,7);midi=zeros(3,7);names=cell(3,7);
    for o=1:3
        fprintf('%s：\n',labels{o});
        for d=1:7
            [freq(o,d),midi(o,d),names{o,d}]=ScoreData.frequency(d,shifts(o),keys{k});
            fprintf('%d=%s (%.2f Hz)  ',d,names{o,d},freq(o,d));
            row=row+1;
            detail(row,:)={keys{k},d,names{o,d},midi(o,d),freq(o,d),shifts(o),registers{o}};
        end
        fprintf('\n');
    end
    assert(max(abs(freq(1,:)*2-freq(2,:)))<1e-9);
    assert(max(abs(freq(2,:)*2-freq(3,:)))<1e-9);
    for d=1:7
        wrow=wrow+1;
        wide(wrow,:)={keys{k},d,names{1,d},midi(1,d),freq(1,d), ...
            names{2,d},midi(2,d),freq(2,d),names{3,d},midi(3,d),freq(3,d)};
    end
end
T=cell2table(detail,'VariableNames', ...
    {'Key','Degree','NoteName','MIDI','Frequency_Hz','OctaveShift','Register'});
W=cell2table(wide,'VariableNames',{'Key','Degree', ...
    'LowNote','LowMIDI','LowHz','MiddleNote','MiddleMIDI','MiddleHz','HighNote','HighMIDI','HighHz'});
detailedFile=fullfile(outputDir,'key_mapping_verification.csv');
comparisonFile=fullfile(outputDir,'key_mapping_octaves.csv');
writetable(T,detailedFile);writetable(W,comparisonFile);
fprintf('\n逐音明细表（147行）：%s\n',detailedFile);
fprintf('低/中/高并列对照表（49行）：%s\n',comparisonFile);
fprintf('LOW=低八度，MIDDLE=中音，HIGH=高八度；已检查倍频关系。\n');
end

function verifyCorrectedScores()
% 核对采样时长和代表性谱面特征，导出参考音频。
root=fileparts(mfilename('fullpath')); out=fullfile(root,'results','corrected_review');
if ~isfolder(out), mkdir(out); end
tags={'dahai','qianqian','qingzang','tongzhuo'};
fs=44100;
summary=cell(4,5);
for k=1:4
    s=ScoreData.load(tags{k});
    [~,y,info]=synthesizeSong(s,s.sourceKey,s.defaultTempo,fs);
    assert(all(isfinite(y)) && max(abs(y))<=1+1e-12);
    assert(abs(info.totalDurationSec-sum(s.beats)*60/s.defaultTempo)<=.5/fs+1e-8);
    assert(sum(info.sampleCounts)==numel(y));
    ScoreData.writeTable(fullfile(out,[s.tag '_note_table.csv']),info);
    audiowrite(fullfile(out,[s.tag '_reread.wav']),AudioOutput.limit(y(:)),fs);
    labels=unique(s.bar,'stable'); preview=s;
    keep=ismember(s.bar,labels(1:min(4,numel(labels)))); last=find(keep,1,'last');
    preview.degrees=s.degrees(1:last); preview.octaves=s.octaves(1:last);
    preview.beats=s.beats(1:last); preview.tieNext=s.tieNext(1:last);
    preview.tieNext(end)=false;
    preview.bar=s.bar(1:last);preview.reviewStatus=s.reviewStatus(1:last);
    [~,slow,~]=synthesizeSong(preview,s.sourceKey,s.defaultTempo*.5,fs);
    audiowrite(fullfile(out,[s.tag '_first4bars_slow.wav']),AudioOutput.limit(slow(:)),fs);
    summary(k,:)={s.tag,s.sourceKey,numel(s.degrees),sum(s.beats),info.totalDurationSec};
end
T=cell2table(summary,'VariableNames',{'Song','Key','PrintedEventsAfterRepeat','QuarterBeats','DurationSec'});
writetable(T,fullfile(out,'matlab_execution_summary.csv'));
disp(T);
s=ScoreData.load('dahai');assert(isequal(s.beats(1:4),[.5 .5 1.5 .5]));
assert(any(s.octaves==-1));
i=find(strcmp(s.bar,'A11'));assert(isequal(s.beats(i),[.5 .5 .5 .25 .25 .5 .5]));
i=find(strcmp(s.bar,'C06'));assert(isequal(s.octaves(i),[-1 -1 0]));
i=find(strcmp(s.bar,'A26'));assert(s.tieNext(i(end)));
s=ScoreData.load('tongzhuo');assert(numel(unique(s.bar))==63);
assert(numel(s.degrees)==121 && abs(sum(s.beats)-189)<1e-10);
i=find(strcmp(s.bar,'I11'));assert(isequal(s.beats(i),[1.5 1.5]));
i=find(strcmp(s.bar,'C16'));assert(~isempty(i) && s.degrees(i)==1 && s.octaves(i)==1);
i=find(strcmp(s.bar,'C04'));assert(all(s.octaves(i)==1));
s=ScoreData.load('qianqian');assert(isequal(s.octaves(1:4),[0 0 1 1]));
assert(all(abs(s.beats(1:4)-.25)<1e-12));
s=ScoreData.load('qingzang');
meta=jsondecode(fileread(fullfile(root,'score_transcriptions','metadata.json')));
reps=1;if isfield(meta.qingzang,'repeat'),reps=2;end
expected=repmat([2 .5 .5 .5 .25 .25],1,reps);
assert(isequal(s.beats(strcmp(s.bar,'A01')),expected));
fprintf('PASS: corrected score checks and WAV/CSV exports.\n');
end
