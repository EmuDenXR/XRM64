$ErrorActionPreference='Stop'
$taskRoot=(Join-Path $PSScriptRoot '../../Build/QuestToolchain')
New-Item -ItemType Directory -Force -Path $taskRoot | Out-Null
$ProgressPreference='SilentlyContinue'
function Fetch($url,$path,$hash,$algorithm){
 if(!(Test-Path -LiteralPath $path)){Write-Output "Downloading $([IO.Path]::GetFileName($path))";Invoke-WebRequest -Uri $url -OutFile $path}
 if((Get-FileHash -LiteralPath $path -Algorithm $algorithm).Hash -ne $hash){throw "Checksum mismatch: $path"}
}
if(!(Test-Path (Join-Path $taskRoot 'repository2-1.xml'))){Invoke-WebRequest 'https://dl.google.com/android/repository/repository2-1.xml' -OutFile (Join-Path $taskRoot 'repository2-1.xml')}
[xml]$taskRepo=Get-Content (Join-Path $taskRoot 'repository2-1.xml') -Raw
if(!(Test-Path (Join-Path $taskRoot 'jdk17-assets.json'))){Invoke-WebRequest 'https://api.adoptium.net/v3/assets/latest/17/hotspot?architecture=x64&image_type=jdk&os=windows' -OutFile (Join-Path $taskRoot 'jdk17-assets.json')}
$taskArchive=$taskRepo.SelectNodes("//*[local-name()='remotePackage' and @path='cmdline-tools;latest']//*[local-name()='archive']") | Where-Object {$_.'host-os' -eq 'windows'} | Select-Object -First 1
$taskJdk=(Get-Content (Join-Path $taskRoot 'jdk17-assets.json') -Raw | ConvertFrom-Json)[0].binary.package
Fetch $taskJdk.link (Join-Path $taskRoot 'jdk17.zip') $taskJdk.checksum 'SHA256'
Fetch ('https://dl.google.com/android/repository/'+$taskArchive.complete.url) (Join-Path $taskRoot 'cmdline-tools.zip') ([string]$taskArchive.complete.checksum) 'SHA1'
if(!(Test-Path (Join-Path $taskRoot 'jdk-unpack'))){Expand-Archive -LiteralPath (Join-Path $taskRoot 'jdk17.zip') -DestinationPath (Join-Path $taskRoot 'jdk-unpack')}
$taskJava=Get-ChildItem (Join-Path $taskRoot 'jdk-unpack') -Directory | Where-Object {Test-Path (Join-Path $_.FullName 'bin\java.exe')} | Select-Object -First 1
if(!$taskJava){throw 'JDK missing after extraction'}
$env:JAVA_HOME=$taskJava.FullName
$env:PATH=(Join-Path $env:JAVA_HOME 'bin')+';'+$env:PATH
$taskSdk=Join-Path $taskRoot 'sdk'
$taskManager=Join-Path $taskSdk 'cmdline-tools\latest\bin\sdkmanager.bat'
if(!(Test-Path $taskManager)){
 Expand-Archive -LiteralPath (Join-Path $taskRoot 'cmdline-tools.zip') -DestinationPath (Join-Path $taskRoot 'cli-unpack') -Force
 New-Item -ItemType Directory -Force -Path (Join-Path $taskSdk 'cmdline-tools') | Out-Null
 Copy-Item -LiteralPath (Join-Path $taskRoot 'cli-unpack\cmdline-tools') -Destination (Join-Path $taskSdk 'cmdline-tools\latest') -Recurse
}
Write-Output 'Installing isolated Android SDK/NDK packages'
(1..25 | ForEach-Object {'y'}) | & $taskManager "--sdk_root=$taskSdk" --licenses
if($LASTEXITCODE){throw 'SDK license setup failed'}
& $taskManager "--sdk_root=$taskSdk" 'platform-tools' 'platforms/android-32' 'build-tools/35.0.0' 'ndk/28.2.13676358' 'cmake/3.22.1'
if($LASTEXITCODE){throw 'SDK package installation failed'}
foreach($required in @('platforms\android-32\android.jar','build-tools\35.0.0\aapt2.exe','ndk\28.2.13676358\build\cmake\android.toolchain.cmake','cmake\3.22.1\bin\ninja.exe')){
 if(!(Test-Path (Join-Path $taskSdk $required))){throw "SDK package missing: $required"}
}
$taskState=[ordered]@{java=$taskJava.FullName;sdk=$taskSdk;ndk=(Join-Path $taskSdk 'ndk\28.2.13676358');buildTools='35.0.0';platform='android-32';globalEnvironmentChanged=$false;jdkSource=$taskJdk.link;jdkSha256=$taskJdk.checksum;cliArchive=$taskArchive.complete.url;cliSha1=([string]$taskArchive.complete.checksum)}
$taskState | ConvertTo-Json | Set-Content (Join-Path $taskRoot 'toolchain.json')
& (Join-Path $taskJava.FullName 'bin\java.exe') -version
Write-Output 'Quest toolchain installed; PC preview untouched.'
