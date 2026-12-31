$ErrorActionPreference='Stop'
$src=Join-Path (Split-Path -Parent $PSScriptRoot) 'radio\src'
function Get-Snippet([string]$File,[string]$Pattern){
    $matches=[regex]::Matches([IO.File]::ReadAllText("$src\$File"),"(?ms)$Pattern")
    if($matches.Count -ne 1){throw "Check extraction for $File $Pattern"}
    return $matches[0].Value
}
$engine=Get-Snippet radio_engine.hpp '^struct NowPlaying \{.*?^inline bool is_player_prompt\(.*?^\}'
$kind=Get-Snippet windows_dj.hpp '^enum class Break .*?;'
$sched=Get-Snippet windows_dj.hpp '^struct Schedule \{.*?^\};'
$blocked=Get-Snippet plugin.cpp '^[ ]*vice_break\.blocked=!talk_free.*?;'
$tick=Get-Snippet plugin.cpp '^[ ]*static int previous_source=-1;.*?run_segment\(air\.now_playing\(\).*?Break::reaction\);'
$identity=Get-Snippet plugin.cpp '^[ ]*identity=track\.title\.empty\(\).*?;|^[ ]*identity=\(track\.title\.empty\(\).*?;'
$before='identity=track.title.empty()?std::string{}:track.artist+"\n"+track.title;'
$after='identity=(track.title.empty() || fm::is_player_prompt(track))?std::string{}:track.artist+"\n"+track.title;'
if(!$tick.Contains($identity) -or !$tick.Contains('host.preview()')){throw 'Check the source dispatch branch'}
if($identity.Trim() -eq $before){$candidate=$after; 'Source baseline. Testing an in-memory patch.'}
elseif($identity.Contains('is_player_prompt')){$candidate=$identity.Trim();'Source contains prompt fix. Testing it against the old baseline.'}
else{throw 'Unexpected identity expression'}
$prior=$env:TEMP
$oldTmp=$env:TMP
Push-Location $PSScriptRoot
try {
    $env:TEMP=$env:TMP=$PSScriptRoot
    [IO.File]::WriteAllText("$PSScriptRoot\Source.inc","namespace fm { $engine namespace dj { $kind $sched } }")
    [IO.File]::WriteAllText("$PSScriptRoot\Dispatch.inc",$blocked+"`n"+$tick.Replace($identity,"                if constexpr (Fixed) { $candidate } else { $before }"))
    $vc='C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat'
    & $env:ComSpec /d /c "call ""$vc"" >nul && cl.exe /nologo /std:c++20 /EHsc /utf-8 /O2 /MT Check.cpp /Fe:Check.exe"
    if($LASTEXITCODE){throw 'Compile failed'}
    & "$PSScriptRoot\Check.exe"
    if($LASTEXITCODE){throw 'Regression test failed'}
} finally {
    $env:TEMP=$prior
    $env:TMP=$oldTmp
    Pop-Location
}
