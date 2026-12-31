$ErrorActionPreference='Stop'
$src=Split-Path -Parent $PSScriptRoot
$run=Join-Path $PSScriptRoot ([guid]::NewGuid().ToString('N'))
$fixture="$run\fixture"
$studio="$fixture\dj-r4"
$drive="$src\package\payload\plugins\gta6-custom-radio\dj-r4"
if(!(Test-Path $drive)){$drive="$src\..\payload\plugins\gta6-custom-radio\dj-r4"}
[void][IO.Directory]::CreateDirectory($studio)
[IO.File]::WriteAllText("$fixture\scratch-only",'fixture')
foreach($sub in 'FennecLocal','NinaEvents','NinaFavorites'){
    Copy-Item -LiteralPath "$drive\$sub" -Destination "$studio\$sub" -Recurse
}
$savedTemp=$env:TEMP
$savedTmp=$env:TMP
Push-Location $run
try{
    $env:TEMP=$run
    $env:TMP=$run
    $engine=[IO.File]::ReadAllText("$src\radio\src\radio_engine.hpp")
    $plugin=[IO.File]::ReadAllText("$src\radio\src\plugin.cpp")
    $prompt=[regex]::Match($engine,'(?ms)^struct NowPlaying \{.*?^inline bool is_player_prompt\(.*?^\}')
    $blocked=[regex]::Match($plugin,'(?m)^\s*vice_break\.blocked=!talk_free.*?;')
    $schedule=[regex]::Match($plugin,'(?ms)^\s*if\(!talk_free\)host\.silence\(\);.*?run_segment\(air\.now_playing\(\).*?Break::reaction\);')
    if(!$prompt.Success -or !$blocked.Success -or !$schedule.Success -or !$schedule.Value.Contains('host.preview()')){throw 'Check the scheduler source snippet.'}
    [IO.File]::WriteAllText("$run\Prompt.inc",$prompt.Value)
    [IO.File]::WriteAllText("$run\Schedule.inc",$blocked.Value+[Environment]::NewLine+$schedule.Value)
    $vc='C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'
    & $env:ComSpec /d /c "call ""$vc"" >nul && cl.exe /nologo /std:c++20 /O2 /MT /EHsc /DNOMINMAX /utf-8 /I. ..\Check.cpp /Fe:Check.exe"
    if($LASTEXITCODE){throw 'Compile failed'}
    & "$run\Check.exe"
    if($LASTEXITCODE){throw 'Playback check failed'}
}finally{
    Pop-Location
    $env:TEMP=$savedTemp
    $env:TMP=$savedTmp
}
