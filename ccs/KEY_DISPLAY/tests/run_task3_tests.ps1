$ErrorActionPreference='Stop'
$taskRoot=Split-Path -Parent $PSScriptRoot
$taskLcc='C:\Program Files\MATLAB\R2021a\sys\lcc64\lcc64'
Push-Location $taskRoot
try {
    $sources=@('tests/task3_host_test.c','piano_audio.c','music_player.c','audio_effects.c','app_controls.c')
    $objects=@()
    foreach($source in $sources) {
        & "$taskLcc\bin\lcc64.exe" "-I$taskLcc\include64" -Itests -I. $source
        if($LASTEXITCODE){throw ('Compilation failed: '+$source)}
        $objects+=([IO.Path]::ChangeExtension($source.Replace('/','\'),'.obj'))
    }
    & "$taskLcc\bin\lcclnk64.exe" "-L$taskLcc\lib64" -o tests\task3_host_test.exe @objects
    if($LASTEXITCODE){throw 'Host link failed'}
    foreach($obj in $objects){if(-not $obj.StartsWith('tests\')){Move-Item -LiteralPath $obj -Destination ('tests/'+$obj) -Force}}
    & '.\tests\task3_host_test.exe'
    if($LASTEXITCODE){throw 'Task3 host tests failed'}
} finally {Pop-Location}
