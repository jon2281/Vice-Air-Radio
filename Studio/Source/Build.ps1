[CmdletBinding()]
param([string]$TestFolder)
$ErrorActionPreference='Stop'
$fx="$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319"
$compiler="$fx\csc.exe"
$speech=Get-ChildItem -LiteralPath "$env:WINDIR\Microsoft.NET\assembly\GAC_MSIL\System.Speech" -Filter 'System.Speech.dll' -File -Recurse | Select-Object -First 1
if(!$speech){throw 'The Windows .NET Framework System.Speech assembly is required.'}
$bin=Split-Path $PSScriptRoot -Parent
$test=Join-Path $PSScriptRoot ("build-"+[Guid]::NewGuid().ToString("N"))
if($TestFolder){$test=$TestFolder}
[void][IO.Directory]::CreateDirectory($bin)
[void][IO.Directory]::CreateDirectory($test)
# Reuse the waveform in the window header as the native desktop icon.
Add-Type -AssemblyName System.Drawing
$sizes=@(16,24,32,48,64,128,256)
$ico=[IO.BinaryWriter]::new([IO.File]::Create("$test\studio.ico"))
try{
 $ico.Write([uint16]0)
 $ico.Write([uint16]1)
 $ico.Write([uint16]$sizes.Count)
 $offset=6+16*$sizes.Count
 $images=[Collections.Generic.List[byte[]]]::new()
 foreach($size in $sizes){
  $bmp=[Drawing.Bitmap]::new($size,$size)
  $g=[Drawing.Graphics]::FromImage($bmp)
  $brush=[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml('#1E2636'))
  $pen=[Drawing.Pen]::new([Drawing.ColorTranslator]::FromHtml('#74E9CD'),4)
  $buffer=[IO.MemoryStream]::new()
  try{
   $g.SmoothingMode=[Drawing.Drawing2D.SmoothingMode]::AntiAlias
   $g.ScaleTransform($size/64.0,$size/64.0)
   $g.FillEllipse($brush,0,0,64,64)
   $pen.StartCap=[Drawing.Drawing2D.LineCap]::Round
   $pen.EndCap=[Drawing.Drawing2D.LineCap]::Round
   $x=12
   foreach($half in @(4,12,19,8,15,4)){
    $g.DrawLine($pen,$x,(32-$half),$x,(32+$half))
    $x+=8
   }
   $bmp.Save($buffer,[Drawing.Imaging.ImageFormat]::Png)
   $images.Add($buffer.ToArray())
   $ico.Write([byte]($size%256))
   $ico.Write([byte]($size%256))
   $ico.Write([uint16]0)
   $ico.Write([uint16]1)
   $ico.Write([uint16]32)
   $ico.Write([uint32]$buffer.Length)
   $ico.Write([uint32]$offset)
   $offset+=$buffer.Length
  }finally{$buffer.Dispose();$pen.Dispose();$brush.Dispose();$g.Dispose();$bmp.Dispose()}
 }
 foreach($bytes in $images){$ico.Write($bytes)}
}finally{$ico.Dispose()}
$flags=@(
 '/nologo','/codepage:65001','/platform:x64','/optimize+','/debug-',
 '/r:System.Web.Extensions.dll',"/r:$fx\System.Xaml.dll","/r:$($speech.FullName)",
 "/r:$fx\WPF\WindowsBase.dll","/r:$fx\WPF\PresentationCore.dll","/r:$fx\WPF\PresentationFramework.dll",
 "/resource:$PSScriptRoot\NinaDesk.xaml,NinaDesk.xaml","/resource:$PSScriptRoot\Studio.xaml,Studio.xaml","/win32manifest:$PSScriptRoot\app.manifest","/win32icon:$test\studio.ico",
 "$PSScriptRoot\Session.cs","$PSScriptRoot\ScriptReader.cs","$PSScriptRoot\NinaDesk.cs","$PSScriptRoot\Picks.cs","$PSScriptRoot\Facts.cs","$PSScriptRoot\Studio.cs",
 "$PSScriptRoot\JokeWriter.cs","$PSScriptRoot\SessionIdeas.cs",
 "/resource:$PSScriptRoot\WriterSetup.xaml,WriterSetup.xaml","$PSScriptRoot\WriterSetup.cs","$PSScriptRoot\WriterWindow.cs"
)
& $compiler /target:exe /main:Tests "/out:$test\StudioTests.exe" @flags "$PSScriptRoot\Tests.cs"
if($LASTEXITCODE){throw 'Test compile failed'}
& "$test\StudioTests.exe"
if($LASTEXITCODE){throw 'Offline tests failed'}
& $compiler /target:winexe /main:Studio "/out:$bin\ViceAirStudio.exe" @flags
if($LASTEXITCODE){throw 'Studio compile failed'}
Get-FileHash -LiteralPath "$bin\ViceAirStudio.exe" -Algorithm SHA256 | Format-List

