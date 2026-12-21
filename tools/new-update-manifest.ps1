#Requires -Version 7.0
param(
    [Parameter(Mandatory)][ValidatePattern('^\d+\.\d+\.\d+$')][string]$Version,
    [Parameter(Mandatory)][string]$Archive
)
$ErrorActionPreference = 'Stop'
$zip = Get-Item -LiteralPath $Archive
if ($zip.Name -cne 'LightView-win64.zip' -or $zip.Length -le 0 -or $zip.Length -gt 256MB) {
    throw 'Unexpected portable archive name or size'
}
$notes = @{zh_CN=@(); en=@()}
$language = ''
foreach ($line in Get-Content -LiteralPath "$PSScriptRoot/../docs/RELEASE-v$Version.md" -Encoding utf8) {
    if ($line -ceq "## 轻览 $Version · 简体中文") { $language='zh_CN' }
    elseif ($line -ceq "## LightView $Version · English") { $language='en' }
    elseif ($line.StartsWith('#')) { $language='' }
    elseif ($language -and $line.StartsWith('- ')) {
        $notes[$language] += '• ' + $line.Substring(2).Replace('**','').Trim()
    }
}
if (!$notes.zh_CN.Count -or !$notes.en.Count) { throw 'Both Chinese and English release notes are required' }
$manifest = [ordered]@{
    version = $Version
    size = $zip.Length
    sha256 = (Get-FileHash -LiteralPath $zip.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
    notes = [ordered]@{zh_CN=$notes.zh_CN -join "`n"; en=$notes.en -join "`n"}
} | ConvertTo-Json -Compress
if ([Text.Encoding]::UTF8.GetByteCount($manifest) -gt 16384) { throw 'Shorten release notes to fit 16 KiB' }
Set-Content -LiteralPath (Join-Path $zip.DirectoryName 'LightView-update.json') -Value $manifest -NoNewline -Encoding utf8NoBOM
