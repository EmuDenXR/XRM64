param([string]$ToolRoot=(Join-Path $PSScriptRoot '../../Build/QuestToolchain'),[string]$BuildRoot=(Join-Path $PSScriptRoot '../../Build/Quest-Standalone'))
$ErrorActionPreference='Stop'
$repo=(Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$state=Get-Content (Join-Path $ToolRoot 'toolchain.json') -Raw | ConvertFrom-Json
$env:JAVA_HOME=$state.java
$env:PATH=(Join-Path $state.java 'bin')+';'+$env:PATH
$cmake=Join-Path $state.sdk 'cmake\3.22.1\bin\cmake.exe'
$ninja=Join-Path $state.sdk 'cmake\3.22.1\bin\ninja.exe'
$bin=Join-Path $BuildRoot 'arm64'
function Check($step){if($LASTEXITCODE){throw "$step failed ($LASTEXITCODE)"}}
& (Join-Path $PSScriptRoot 'Install-Dependencies.ps1') -ToolRoot $ToolRoot
& C:\msys64\ucrt64\bin\python.exe (Join-Path $PSScriptRoot 'Prepare-Sources.py') (Join-Path $BuildRoot 'sources');Check 'Source preparation'
& $cmake -S (Join-Path $repo 'Platforms\Quest') -B $bin -G Ninja "-DCMAKE_MAKE_PROGRAM=$($ninja.Replace('\','/'))" "-DCMAKE_TOOLCHAIN_FILE=$($state.ndk.Replace('\','/'))/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 "-DDEPS=$($ToolRoot.Replace('\','/'))/deps" "-DQUEST_GLIDE_SOURCE=$($BuildRoot.Replace('\','/'))/sources/glide" -DCMAKE_BUILD_TYPE=Release
Check 'CMake configure'
& $cmake --build $bin -j 8;Check 'Native build'
$out=Join-Path $BuildRoot 'apk';New-Item -ItemType Directory -Force $out | Out-Null
$bt=Join-Path $state.sdk "build-tools\$($state.buildTools)"
$unsigned=Join-Path $out 'native-unsigned.apk'
$aligned=Join-Path $out 'native-aligned.apk'
$apk=Join-Path $out 'XRMG64-Quest-0.2.2-capture-alpha.apk'
& (Join-Path $bt 'aapt2.exe') link -o $unsigned --manifest (Join-Path $repo 'Platforms\Quest\AndroidManifest.xml') -I (Join-Path $state.sdk 'platforms\android-32\android.jar')
Check 'Android manifest packaging'
& C:\msys64\ucrt64\bin\python.exe (Join-Path $PSScriptRoot 'Package-Apk.py') $bin $ToolRoot $unsigned;Check 'Native payload packaging'
& (Join-Path $bt 'zipalign.exe') -P 16 -f 4 $unsigned $aligned;Check 'APK alignment'
$key=Join-Path $ToolRoot 'quest-debug.keystore'
if(!(Test-Path $key)){
 & (Join-Path $state.java 'bin\keytool.exe') -genkeypair -keystore $key -storepass android -keypass android -alias androiddebugkey -keyalg RSA -keysize 2048 -validity 10000 -dname 'CN=XRMG64 Local Debug,O=XRMG64,C=EG'
 Check 'Local debug signing key'
}
& (Join-Path $bt 'apksigner.bat') sign --ks $key --ks-pass pass:android --key-pass pass:android --out $apk $aligned;Check 'APK signing'
& (Join-Path $bt 'apksigner.bat') verify --verbose $apk;Check 'APK signature verification'
& (Join-Path $bt 'zipalign.exe') -c -P 16 4 $apk;Check 'APK alignment verification'
Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'Run-Quest.ps1') -Destination (Join-Path $BuildRoot 'RUN-QUEST.ps1')
Get-FileHash $apk -Algorithm SHA256
Write-Output "APK_READY=$apk"
