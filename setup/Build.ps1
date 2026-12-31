param(
    [Parameter(Mandatory=$true)][string]$PackageRoot,
    [switch]$Test,
    [switch]$InventoryOnly,
    [string]$PreviewPath,
    [string]$PreviousPayload,
    [string]$PreviousBridge,
    [string]$Earlier55
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath $PackageRoot).ProviderPath
$payload = Join-Path $root 'payload'
if ((Get-Item -LiteralPath $payload -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) {
    throw 'Linked payload folder'
}
if (Get-ChildItem -LiteralPath $payload -Directory -Recurse -Force |
    Where-Object { $_.Attributes -band [IO.FileAttributes]::ReparsePoint }) { throw 'Linked payload folder' }
$compiler = Join-Path $env:windir 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$utf8 = New-Object System.Text.UTF8Encoding($false)
$files = Get-ChildItem -LiteralPath $payload -File -Recurse -Force
[string[]]$lines = foreach ($file in $files) {
    if ($file.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw 'Linked payload file' }
    $relative = $file.FullName.Substring($payload.Length+1).Replace('\','/')
    if ($relative -notmatch '^(plugins|scripts)/' -or $relative -match '\.once$') {
        throw "Unexpected payload entry $relative"
    }
    $relative + '|' + (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
}
[Array]::Sort($lines, [StringComparer]::Ordinal)
$bytes = $utf8.GetBytes([string]::Join([char]10, $lines) + [char]10)
$sha = [Security.Cryptography.SHA256]::Create()
try { $hash = [BitConverter]::ToString($sha.ComputeHash($bytes)).Replace('-','') }
finally { $sha.Dispose() }
if ($InventoryOnly) {
    Write-Output "R5.5 inventory SHA-256 $hash for $($lines.Count) files."
    return
}
# Changing the distribution requires a review of the exact relative names and contents.
$approved = 'D0448240B0818FDC72C2A8D85C47E5F0248E4B5A7E4502F999C9AE6C37D9B073'
if ($hash -ne $approved) {
    throw "Unexpected R5.5 payload. Digest $hash for $($lines.Count) files."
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
    if ($Test -or $PreviewPath -or $PreviousPayload) {
        & $compiler /target:exe /main:TestSetup "/out:$scratch\Tests.exe" @options "$PSScriptRoot\Tests.cs"
        if ($LASTEXITCODE) { throw 'Test build failed' }
        if ($PreviousPayload) {
            if (!$PreviewPath) { $PreviewPath = Join-Path $scratch "setup.png" }
            $prior = (Resolve-Path -LiteralPath $PreviousPayload).ProviderPath
            if ($PreviousBridge) {
                $addon = (Resolve-Path -LiteralPath $PreviousBridge).ProviderPath
                if ($Earlier55) {
                    $early = (Resolve-Path -LiteralPath $Earlier55).ProviderPath
                    & "$scratch\Tests.exe" $payload $scratch ([IO.Path]::GetFullPath($PreviewPath)) $prior $addon $early
                } else {
                    & "$scratch\Tests.exe" $payload $scratch ([IO.Path]::GetFullPath($PreviewPath)) $prior $addon
                }
            } else {
                & "$scratch\Tests.exe" $payload $scratch ([IO.Path]::GetFullPath($PreviewPath)) $prior
            }
        } elseif ($PreviewPath) {
            & "$scratch\Tests.exe" $payload $scratch ([IO.Path]::GetFullPath($PreviewPath))
        } else { & "$scratch\Tests.exe" $payload $scratch }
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
