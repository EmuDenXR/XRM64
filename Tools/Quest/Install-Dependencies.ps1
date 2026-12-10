param([string]$ToolRoot=(Join-Path $PSScriptRoot '../../Build/QuestToolchain'))
$ErrorActionPreference='Stop';$ProgressPreference='SilentlyContinue'
$deps=Join-Path $ToolRoot 'deps';New-Item -ItemType Directory -Force $deps | Out-Null
$packages=@(
 @('SDL','https://github.com/libsdl-org/SDL/archive/refs/tags/release-2.32.10.zip','7A3C207B8509EDC487D658DF357AD764CD852D68FE248D307B25C0741D52FDF0'),
 @('libpng','https://github.com/pnggroup/libpng/archive/refs/tags/v1.6.50.zip','F6BB2544D2CF5465AF3A695DEE0B7EACFF82F11A50AA4672EF0E19DF6E16D455'),
 @('OpenXR','https://github.com/KhronosGroup/OpenXR-SDK/archive/refs/tags/release-1.1.65.zip','6271009B5295563EAF290A09E7DEEFE1A31D04357154E36E4E8EE067BE263B45'),
 @('openxr-loader','https://repo.maven.apache.org/maven2/org/khronos/openxr/openxr_loader_for_android/1.1.65/openxr_loader_for_android-1.1.65.aar','A298C326085B09181C85235FB04D37510939BD30938ED4322C093C09780E8643')
)
foreach($package in $packages){
 $archive=Join-Path $deps ($package[0]+'.zip');$destination=Join-Path $deps $package[0]
 if(!(Test-Path $archive)){Invoke-WebRequest $package[1] -OutFile $archive}
 if((Get-FileHash $archive -Algorithm SHA256).Hash -ne $package[2]){throw "Dependency checksum mismatch: $archive"}
 if(!(Test-Path $destination)){Expand-Archive -LiteralPath $archive -DestinationPath $destination}
}
Write-Output 'Pinned Quest dependencies verified.'
