param([switch]$ScreenOnly,[string]$ToolRoot=(Join-Path $PSScriptRoot '../../Build/QuestToolchain'))
$ErrorActionPreference='Stop'
$adb=Join-Path $ToolRoot 'sdk\platform-tools\adb.exe'
& $adb shell am force-stop org.drm1986.xrmg64.quest
if($LASTEXITCODE){throw 'Quest app stop failed'}
$mode=if($ScreenOnly){'true'}else{'false'}
& $adb shell am start -a android.intent.action.MAIN -c com.oculus.intent.category.VR -n org.drm1986.xrmg64.quest/android.app.NativeActivity --ez screen_only $mode
if($LASTEXITCODE){throw 'Quest app launch failed'}
