param(
    [Parameter(Mandatory=$true)][string]$PackageRoot,
    [switch]$Test
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath $PackageRoot).ProviderPath
$payload = Join-Path $root 'payload'
$compiler = Join-Path $env:windir 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$utf8 = New-Object System.Text.UTF8Encoding($false)
$files = Get-ChildItem -LiteralPath $payload -File -Recurse -Force
[string[]]$lines = foreach ($file in $files) {
    if ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Linked payload file' }
    $relative = $file.FullName.Substring($payload.Length+1).Replace('\','/')
    $relative + '|' + (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
}
[Array]::Sort($lines, [StringComparer]::Ordinal)
$bytes = $utf8.GetBytes([string]::Join([char]10, $lines) + [char]10)
$sha = [Security.Cryptography.SHA256]::Create()
try { $hash = [BitConverter]::ToString($sha.ComputeHash($bytes)).Replace('-','') }
finally { $sha.Dispose() }
# Changing the distribution requires a review of the exact relative names and contents.
if ($hash -ne 'CD6685917509297443595D1E3C9B482407055339E92894E0DE05B67E1B1005B4') {
    throw "This is not the reviewed R5.2.1 payload. Digest $hash for $($lines.Count) files."
}
$scratch = Join-Path ([IO.Path]::GetTempPath()) ('ViceAirBuild-' + [guid]::NewGuid().ToString('N'))
$null = [IO.Directory]::CreateDirectory($scratch)
try {
    [IO.File]::WriteAllBytes("$scratch\inventory.txt", $bytes)
    $options = @('/nologo','/codepage:65001','/platform:x64','/optimize+','/debug-',
        '/r:System.Drawing.dll','/r:System.Windows.Forms.dll',"/resource:$scratch\inventory.txt,inventory.txt",
        "$PSScriptRoot\Installer.cs", "$PSScriptRoot\Window.cs")
    & $compiler /target:winexe "/win32manifest:$PSScriptRoot\app.manifest" "/out:$scratch\Vice Air Setup.exe" @options
    if ($LASTEXITCODE) { throw 'Setup build failed' }
    if ($Test) {
        & $compiler /target:exe /main:TestSetup "/out:$scratch\Tests.exe" @options "$PSScriptRoot\Tests.cs"
        if ($LASTEXITCODE) { throw 'Test build failed' }
        & "$scratch\Tests.exe" $payload $scratch
        if ($LASTEXITCODE) { throw 'Setup tests failed' }
    }
    Copy-Item -LiteralPath "$scratch\Vice Air Setup.exe" -Destination "$root\Vice Air Setup.exe" -Force
    Write-Output "Verified $($lines.Count) files. Built $root\Vice Air Setup.exe"
} finally {
    # This directory was allocated above and contains only compiler and test output.
    $actual = Get-Item -LiteralPath $scratch
    if (($actual.Parent.FullName.TrimEnd('\') -eq [IO.Path]::GetTempPath().TrimEnd('\')) -and
        ($actual.Name -match '^ViceAirBuild-[a-f0-9]{32}$') -and
        !($actual.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        Remove-Item -LiteralPath $actual.FullName -Force -Recurse
    }
}
