param([string]$ToolRoot=(Join-Path $PSScriptRoot '../../Build/QuestToolchain'),[string]$BuildRoot=(Join-Path $PSScriptRoot '../../Build/Quest-Standalone'),[string]$RomPath,[string]$Serial)
$ErrorActionPreference='Stop'
$adb=Join-Path $ToolRoot 'sdk\platform-tools\adb.exe'
$package='org.drm1986.xrmg64.quest'
function Check($step){if($LASTEXITCODE){throw "$step failed ($LASTEXITCODE)"}}
if(!$Serial){
 $devices=@(& $adb devices | Where-Object {$_ -match '^\S+\s+device$'} | ForEach-Object {($_ -split '\s+')[0]})
 if($devices.Count -ne 1){throw 'Connect exactly one authorized Quest, or specify -Serial'}
 $Serial=$devices[0]
}
$model=& $adb -s $Serial shell getprop ro.product.model;Check 'Device model'
if($model -notmatch 'Quest'){throw "Selected device is not a Quest: $model"}
$apk=Join-Path $BuildRoot 'apk\XRMG64-Quest-0.2.2-capture-alpha.apk'
& $adb -s $Serial install -r $apk;Check 'APK install'
if($RomPath){
 $rom=(Resolve-Path -LiteralPath $RomPath).Path
 $size=(Get-Item -LiteralPath $rom).Length
 if($size -lt 4096 -or $size -gt 64MB){throw 'Unexpected ROM size'}
 & $adb -s $Serial shell run-as $package mkdir -p files/roms;Check 'Private ROM directory'
 # ADB push is binary safe. Temporary device file is removed after private
 # copy verification; the ROM never enters source or the APK.
 $tempRom='/data/local/tmp/xrmg64-'+[guid]::NewGuid().ToString('N')+'.z64'
 & $adb -s $Serial push $rom $tempRom;Check 'Binary ROM transfer'
 & $adb -s $Serial shell run-as $package cp $tempRom files/roms/sm64.z64;Check 'Private ROM copy'
 $remote=(& $adb -s $Serial shell run-as $package sha256sum files/roms/sm64.z64) -join ''
 Check 'Device ROM hash'
 $expected=(Get-FileHash -LiteralPath $rom -Algorithm SHA256).Hash
 if(!$remote.StartsWith($expected,[StringComparison]::OrdinalIgnoreCase)){throw 'Device ROM hash mismatch'}
 & $adb -s $Serial shell rm $tempRom;Check 'Temporary device ROM cleanup'
 Write-Output 'ROM verified in app-private storage; APK contains no ROM.'
}
& $adb -s $Serial shell dumpsys package $package | Select-String 'versionName=|primaryCpuAbi='
Check 'Installed package verification'
Write-Output 'Installed; not launched automatically.'
