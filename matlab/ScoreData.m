classdef ScoreData
% 乐谱数据模块：读取CSV、校验节拍和延音、计算音高、导出音符表。
% 使用 ScoreData.load、ScoreData.frequency 和 ScoreData.writeTable。
    methods (Static)
        function song = load(songName)
        % 输入歌曲标签；输出含级数、八度、节拍、延音及元数据的结构体。
        % CSV是唯一的运行时乐谱来源，避免重复维护硬编码音符数组。
        if nargin<1 || isempty(songName), songName='dahai'; end
        songName=lower(strtrim(songName)); root=fileparts(mfilename('fullpath'));
        meta=jsondecode(fileread(fullfile(root,'score_transcriptions','metadata.json')));
        assert(isfield(meta,songName),'Unknown song tag.'); m=meta.(songName);
        T=readtable(fullfile(root,'score_transcriptions',[songName '_notes.csv']), ...
            'TextType','string','Encoding','UTF-8');
        assert(all(isfinite(T.beats) & T.beats>0));
        assert(all(ismember(T.degree,0:7)) && all(T.octave_shift==fix(T.octave_shift)));
        assert(all(ismember(T.tie_next,[0 1])));
        % 逐小节检查拍数；只有明确标记待确认的节拍差异才允许继续读取。
        bars=unique(T.bar,'stable');
        for j=1:numel(bars)
            ix=T.bar==bars(j); expected=unique(T.nominal_bar_beats(ix));
            assert(numel(expected)==1); actual=sum(T.beats(ix));
            if abs(actual-expected)>1e-8
                assert(any(T.review_status(ix)=="needs_confirmation"), 'Unmarked beat mismatch.');
                warning('Piano:ScoreNeedsConfirmation', ...
                    '%s %s: read %g beats, nominal %g. 请核对对应小节的简谱。',songName,char(bars(j)),actual,expected);
            end
        end
        % 元数据配置反复段时，按小节范围展开；原始CSV不重复存储。
        if isfield(m,'repeat')
            first=find(T.bar==string(m.repeat{1}),1,'first');
            last=find(T.bar==string(m.repeat{2}),1,'last');
            assert(~isempty(first) && ~isempty(last) && first<=last);
            T=T([1:last first:last last+1:height(T)],:);
        end
        song.title=m.title; song.tag=songName; song.sourceKey=m.key;
        song.defaultTempo=m.bpm; song.meterText=m.meter; song.scope=m.scope;
        song.meterNumerator=4; song.meterDenominator=4;
        if strcmp(songName,'dahai') || strcmp(songName,'tongzhuo'), song.meterNumerator=3; end
        song.degrees=T.degree.'; song.octaves=T.octave_shift.';
        song.beats=T.beats.'; song.tieNext=logical(T.tie_next.');
        song.bar=cellstr(T.bar).'; song.reviewStatus=cellstr(T.review_status).';
        % 延音只能连接相邻、同音高且非休止的事件。
        for k=find(song.tieNext)
            assert(k<numel(song.degrees) && song.degrees(k)>0 && ...
                song.degrees(k)==song.degrees(k+1) && song.octaves(k)==song.octaves(k+1), ...
                'Tie must connect equal adjacent non-rest pitches.');
        end
        end

        function [frequencyHz, midiNumber, noteName] = frequency(degree, octaveShift, keyName)
        % degree为0表示休止，1至7为大调级数；octaveShift为整数八度偏移。
        % 返回频率Hz、MIDI编号、音名；休止的MIDI编号为NaN。

        if nargin < 2 || isempty(octaveShift), octaveShift = 0; end
        if nargin < 3 || isempty(keyName), keyName = 'C'; end
        keyName = upper(strtrim(keyName));

        validKeys = {'C','D','E','F','G','A','B'};
        keyRootMidi = [60 62 64 65 67 69 71];
        keyIndex = find(strcmp(keyName, validKeys), 1);
        if isempty(keyIndex)
            error('keyName must be C, D, E, F, G, A, or B.');
        end
        if ~isscalar(degree) || degree ~= round(degree) || degree < 0 || degree > 7
            error('degree must be an integer from 0 to 7, where 0 means rest.');
        end
        if ~isscalar(octaveShift) || octaveShift ~= round(octaveShift)
            error('octaveShift must be an integer.');
        end

        if degree == 0
            frequencyHz = 0;
            midiNumber = NaN;
            noteName = 'Rest';
            return;
        end

        % 自然大调的1至7级相对主音的半音偏移。
        % 以中央C对应MIDI 60为参考，十二平均律换算频率。
        scaleSemitones = [0 2 4 5 7 9 11];
        midiNumber = keyRootMidi(keyIndex) + scaleSemitones(degree) + 12 * octaveShift;
        frequencyHz = 440 * 2^((midiNumber - 69) / 12);

        chromaticNames = {'C','C#','D','D#','E','F','F#','G','G#','A','A#','B'};
        pitchClass = mod(round(midiNumber), 12);
        octaveNumber = floor(midiNumber / 12) - 1;
        noteName = sprintf('%s%d', chromaticNames{pitchClass + 1}, octaveNumber);
        end

        function writeTable(fileName, noteInfo)
        % 导出每个事件的音高、时长、小节、延音及采样点数。
        fid = fopen(fileName, 'w');
        if fid == -1
            error('Could not open output file: %s', fileName);
        end
        cleanupObj = onCleanup(@() fclose(fid)); %#ok<NASGU>
        fprintf(fid, 'Index,ScaleDegree,OctaveShift,NoteName,MIDI,Frequency_Hz,Duration_beats,Duration_s,Start_s,Bar,TieNext,ReviewStatus,ActualSamples\n');
        for k = 1:numel(noteInfo.degree)
            fprintf(fid, '%d,%d,%d,%s,%.0f,%.6f,%.6f,%.6f,%.6f,%s,%d,%s,%d\n', ...
                k, noteInfo.degree(k), noteInfo.octaveShift(k), noteInfo.noteName{k}, ...
                noteInfo.midiNumber(k), noteInfo.frequencyHz(k), noteInfo.beats(k), ...
                noteInfo.durationSec(k), noteInfo.startTimeSec(k),noteInfo.bar{k}, ...
                noteInfo.tieNext(k),noteInfo.reviewStatus{k},noteInfo.sampleCounts(k));
        end
        end

    end
end
