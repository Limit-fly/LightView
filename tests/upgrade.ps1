# Requires PowerShell 7, a portable build and the checks binary with Qt6Test.dll + qoffscreen.dll.
param([Parameter(Mandatory)][string]$Portable,[Parameter(Mandatory)][string]$Checks)
$ErrorActionPreference='Stop'
$package=(Resolve-Path -LiteralPath $Portable).Path
$test=(Resolve-Path -LiteralPath $Checks).Path
if((Split-Path $test -Leaf) -ne 'ViewerChecks.exe'){throw 'Use the test executable'}
$tools=Split-Path $test
$root=(New-Item -ItemType Directory -Path ("update-test-"+[guid]::NewGuid().ToString('N'))).FullName
$oldPath=$env:PATH
$oldProfile=$env:LIGHTVIEW_TEST_PROFILE
$oldPlatform=$env:QT_QPA_PLATFORM
$oldPlugins=$env:QT_PLUGIN_PATH
try {
    $env:PATH="$tools;$oldPath"
    $env:QT_QPA_PLATFORM='offscreen'
    $env:QT_PLUGIN_PATH=$tools
    $env:LIGHTVIEW_TEST_PROFILE=(New-Item -ItemType Directory -Path "$root/profile").FullName
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot '../app.png') -Destination "$root/profile/测试 image.png"
    $log="$root/profile/events.txt"
    $prefs="$root/profile/viewer.ini"
    Set-Content -LiteralPath $prefs -Encoding utf8NoBOM -Value @(
        '[ui]','language=2','[capture]','hotkey=Ctrl+Alt+Y','saveDirectory=C:/Pictures/测试',
        '[window]','closeAction=tray','[other]','unknown=preserve'
    )
    $settingsHash=(Get-FileHash $prefs).Hash
    $new="$root/payload"
    Copy-Item -LiteralPath $package -Destination $new -Recurse
    Copy-Item -LiteralPath $test -Destination "$new/LightView.exe"
    $zip="$root/payload.zip"
    [IO.Compression.ZipFile]::CreateFromDirectory($new,$zip)
    $digest=(Get-FileHash $zip).Hash
    $install="$root/旧版本 Test"
    Copy-Item -LiteralPath $new -Destination $install -Recurse
    $exe="$install/LightView.exe"
    $binary=[IO.File]::Open($exe,[IO.FileMode]::Append)
    $binary.WriteByte(42)
    $binary.Dispose()
    $oldHash=(Get-FileHash $exe).Hash
    Set-Content -LiteralPath "$install/user.txt" -Value 'keep me'
    Set-Content -LiteralPath "$install/Guide.txt" -Value 'old guide'
    Set-Content -LiteralPath "$install/THIRD_PARTY.md" -Value 'old credits'
    $race=foreach($i in 1..8){
        Start-Process -FilePath $exe -WindowStyle Hidden -ArgumentList '--fixture-race' -PassThru
    }
    foreach($p in $race){if(!$p.WaitForExit(18000) -or $p.ExitCode){throw "Race process failed $($p.Id) $($p.ExitCode) $(Get-Content $log)"}}
    $events=Get-Content -LiteralPath $log
    if(@($events|Where-Object {$_ -like 'primary *'}).Count -ne 1 -or @($events|Where-Object {$_ -eq 'forwarded'}).Count -ne 7){
        throw "Expected 1 primary and 7 forwarded launches. $events"
    }
    'PASS single-instance race with 8 launches'
    $background=Start-Process -FilePath $exe -WindowStyle Hidden -ArgumentList '--tray' -PassThru
    for($i=0;$i -lt 100;$i++){
        if((Get-Content -LiteralPath $log) -contains 'tray ready'){break}
        Start-Sleep -Milliseconds 50
    }
    if($i -ge 100){throw 'Tray-only launch failed'}
    $duplicate=Start-Process -FilePath $exe -WindowStyle Hidden -ArgumentList '--tray' -PassThru
    foreach($p in @($duplicate,$background)){
        if(!$p.WaitForExit(8000) -or $p.ExitCode){throw "Tray launch failed $($p.ExitCode)"}
    }
    $events=Get-Content -LiteralPath $log
    if(@($events|Where-Object {$_ -eq 'tray ready'}).Count -ne 1 -or $events[-1] -ne 'still hidden'){
        throw "Duplicate tray launch opened a window or another instance. $events"
    }
    'PASS silent sign-in launch and duplicate launch'
    foreach($rollback in @($true,$false)){
        $lock=$null
        try{
            if($rollback){$lock=[IO.File]::Open("$install/THIRD_PARTY.md",'Open','Read','Read')}
            $expect=if($rollback){'--update-rollback restored'}else{'--update-complete restored'}
            $p=Start-Process -FilePath $exe -ArgumentList ('--fixture-update "'+$zip+'" '+$digest) -WindowStyle Hidden -PassThru
            if(!$p.WaitForExit(45000) -or $p.ExitCode){throw "Install failed $($p.ExitCode) $(Get-Content $log)"}
            for($i=0;$i -lt 300;$i++){
                if((Get-Content -LiteralPath $log) -contains $expect){break}
                Start-Sleep -Milliseconds 100
            }
            if($i -ge 300){throw "Restart failed $(Get-Content $log)"}
            Start-Sleep -Milliseconds 500
            if((Get-FileHash $prefs).Hash -ne $settingsHash){throw 'Preferences changed'}
            if((Get-Content "$install/user.txt") -ne 'keep me'){throw 'Unrelated file changed'}
            if(Get-ChildItem -LiteralPath $install -Force -Filter '.LightView-update-*'){throw 'Staging files left behind'}
            if(Get-ChildItem -LiteralPath "$root/profile" -Force -Filter '*.session'){throw 'Session left behind'}
            if($rollback){
                if((Get-FileHash $exe).Hash -ne $oldHash -or (Get-Content "$install/Guide.txt") -ne 'old guide'){throw 'Rollback mismatch'}
                'PASS locked file, rollback and restart'
            }else{
                if(Test-Path -LiteralPath "$install/updates"){throw 'Downloaded update was not cleaned up'}
                foreach($item in Get-ChildItem -LiteralPath $new -File -Recurse){
                    $rel=[IO.Path]::GetRelativePath($new,$item.FullName)
                    if((Get-FileHash "$install/$rel").Hash -ne (Get-FileHash $item.FullName).Hash){throw "Mismatch $rel"}
                }
                'PASS verified ZIP, replacement, restart, unchanged settings, pins and unrelated files'
            }
        } finally {if($lock){$lock.Dispose()}}
    }
} finally {
    $env:PATH=$oldPath
    $env:LIGHTVIEW_TEST_PROFILE=$oldProfile
    $env:QT_QPA_PLATFORM=$oldPlatform
    $env:QT_PLUGIN_PATH=$oldPlugins
    "Test artifacts: $root"
}
