$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskLcc='C:\Program Files\MATLAB\R2021a\sys\lcc64\lcc64'
Push-Location $taskRoot
try {
    & "$taskLcc\bin\lcc64.exe" "-I$taskLcc\include64" -Itests -I. tests\audio_host_test.c
    if($LASTEXITCODE){throw 'Host test compilation failed'}
    & "$taskLcc\bin\lcc64.exe" "-I$taskLcc\include64" -Itests -I. piano_audio.c
    if($LASTEXITCODE){throw 'Audio core compilation failed'}
    & "$taskLcc\bin\lcclnk64.exe" "-L$taskLcc\lib64" -o tests\audio_host_test.exe audio_host_test.obj piano_audio.obj
    if($LASTEXITCODE){throw 'Host link failed'}
    Move-Item -LiteralPath 'audio_host_test.obj' -Destination 'tests/audio_host_test.obj' -Force
    Move-Item -LiteralPath 'piano_audio.obj' -Destination 'tests/piano_audio_host.obj' -Force
    & '.\tests\audio_host_test.exe'
    if($LASTEXITCODE){throw 'Host execution failed'}
} finally {Pop-Location}
