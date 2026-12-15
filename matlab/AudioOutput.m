classdef AudioOutput
% 音频幅度模块：统一缩放用于音效对比，独立限幅用于批量导出。
    methods (Static)
        function [sine, harmonic, eq, gain] = scaleVariants(sine,harmonic,eq)
        % 对所有版本使用同一缩放系数，保留不同音效之间的相对幅度。
        % 所有通道共享0.90峰值上限，预留输出余量。
        peak=max([max(abs(sine(:))) max(abs(harmonic(:)))]);
        for k=1:numel(eq),% 所有通道共享0.90峰值上限，预留输出余量。
        peak=max(peak,max(abs(eq{k}(:))));end
        gain=min(1,.90/max(peak,eps));
        sine=sine*gain;harmonic=harmonic*gain;
        for k=1:numel(eq),eq{k}=eq{k}*gain;end
        end

        function y = limit(x)
        %LIMITFORWAV 避免写入WAV时出现超出[-1,1]的幅度。
        y = x;
        peak = max(abs(y));
        if ~isempty(peak) && peak > 0.99
            y = 0.99 * y / peak;
        end
        end

    end
end
