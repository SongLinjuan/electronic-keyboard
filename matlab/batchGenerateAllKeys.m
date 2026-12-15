function batchGenerateAllKeys()
% 批量入口：生成四首歌曲在七种大调下的28组谐波音频和音符表。

projectDir = fileparts(mfilename('fullpath'));
if isempty(projectDir), projectDir = pwd; end
cd(projectDir);
outputDir = fullfile(projectDir, 'results', 'all_keys');
if ~exist(outputDir, 'dir'), mkdir(outputDir); end

songTags = {'dahai','qianqian','qingzang','tongzhuo'};
keys = {'C','D','E','F','G','A','B'};
fs = 44100;
manifestFile = fullfile(outputDir, 'batch_manifest.csv');
fid = fopen(manifestFile, 'w');
if fid == -1, error('Cannot create batch manifest.'); end
fprintf(fid, 'SongTag,Key,BPM,Events,Duration_s,WAV,NoteTable\n');
cleanupObj = onCleanup(@() fclose(fid)); %#ok<NASGU>

fprintf('Generating four songs in seven keys (28 WAV files).\n');
for s = 1:numel(songTags)
    song = ScoreData.load(songTags{s});
    for k = 1:numel(keys)
        keyName = keys{k};
        [~, xHarmonic, noteInfo] = synthesizeSong(song, keyName, song.defaultTempo, fs);
        baseName = sprintf('%s_key_%s', song.tag, keyName);
        wavName = [baseName '_harmonics_adsr.wav'];
        csvName = [baseName '_note_table.csv'];
        audiowrite(fullfile(outputDir, wavName), AudioOutput.limit(xHarmonic(:)), fs);
        ScoreData.writeTable(fullfile(outputDir, csvName), noteInfo);
        fprintf(fid, '%s,%s,%g,%d,%.6f,%s,%s\n', song.tag, keyName, ...
            song.defaultTempo, numel(song.degrees), noteInfo.totalDurationSec, wavName, csvName);
        fprintf('  %s | key %s | %.2f s\n', song.tag, keyName, noteInfo.totalDurationSec);
    end
end
fprintf('Done. Files saved to: %s\n', outputDir);
end
