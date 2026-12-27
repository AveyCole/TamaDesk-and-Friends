$ErrorActionPreference="Stop"
$src=Split-Path $PSScriptRoot
$cache="G:\Codex\Cache\PocketV3"
$env:TEMP=$env:TMP="G:\Codex\Temp\PocketV3"
$env:JAVA_HOME="$env:USERPROFILE\dev-tools\jdk-17.0.21.1+2"
$env:Path="$env:JAVA_HOME\bin;$env:Path"
$env:ANDROID_USER_HOME="$cache\android-home"
$ndk="F:\KinoCut Android Tools\android-ndk-r28c\toolchains\llvm\prebuilt\linux-x86_64\sysroot"
$sdk="F:\KinoCut Android Tools\sdk"
$bt="$sdk\build-tools\35.0.0"
$jar="$cache\android.jar"
if(!(Test-Path $jar)){Copy-Item "$sdk\platforms\android-35\android.jar" $jar}
$z="$cache\zig-windows-x86_64-0.13.0"
$build="G:\Codex\Builds\PocketV3\classicapk"
foreach($sub in "assets","classes","lib\arm64-v8a","lib\x86_64","res\drawable"){New-Item -ItemType Directory -Force "$build\$sub"|Out-Null}
Set-Location $build
foreach($arch in "aarch64","x86_64"){
 $abi=if($arch -eq "aarch64"){"arm64-v8a"}else{"x86_64"}
 $target="$arch-linux-android"
 $lib="$ndk\usr\lib\$target\26"
 $objects=@()
 foreach($unit in "$PSScriptRoot\jni.c","$src\bridge.c","$src\cpu.c","$src\hw.c","$src\tamalib.c"){
 $obj="$abi-"+(Split-Path $unit -Leaf)+".o";$objects+=$obj
 & "$z\zig.exe" clang -DV1_TS_EXACT -DV1_REGB -DV1_BZ_HW -DV1_K1_PULL -target "${target}26" -O3 -fPIC -fvisibility=hidden -nostdinc -isystem "$z\lib\include" -isystem "$ndk\usr\include\$target" -isystem "$ndk\usr\include" -c $unit -o $obj
 if($LASTEXITCODE){throw "clang"}}
 & "$z\zig.exe" ld.lld -shared -soname libpocket.so -z max-page-size=16384 --no-undefined @objects "$lib\libc.so" -o "lib\$abi\libpocket.so"
 if($LASTEXITCODE){throw "link"}
}

Copy-Item "$src\*.img","$src\models.csv","$src\layout.csv" assets -Force
Copy-Item "$PSScriptRoot\pocket.png" res\drawable -Force
Copy-Item "$PSScriptRoot\..\..\3ds\art\mametchi.png" assets -Force
Copy-Item "$src\p1.marks" assets -Force
javac "$PSScriptRoot\..\..\mobile\Pastel.java" -encoding UTF-8 -source 8 -target 8 -bootclasspath "$jar;$bt\core-lambda-stubs.jar" -d classes "$PSScriptRoot\Main.java"
if($LASTEXITCODE){throw "javac"}
jar cf compiled.jar -C classes .
& "$bt\d8.bat" --lib $jar --min-api 26 --output . compiled.jar
if($LASTEXITCODE){throw "d8"}
& "$bt\aapt.exe" package -f -M "$PSScriptRoot\AndroidManifest.xml" -S res -A assets -I $jar -F raw.apk
if($LASTEXITCODE){throw "aapt"}
jar uf raw.apk classes.dex lib
if($LASTEXITCODE){throw "jar"}
& "$bt\zipalign.exe" -f 4 raw.apk aligned.apk
if($LASTEXITCODE){throw "align"}
$env:KEY_PASS=[IO.File]::ReadAllText("$env:POCKET_SIGNING\pass")
& "$bt\apksigner.bat" sign --ks "$env:POCKET_SIGNING\pocket.p12" --ks-pass env:KEY_PASS --out PocketClassic.apk aligned.apk
if($LASTEXITCODE){throw "sign"}
& "$bt\apksigner.bat" verify --verbose PocketClassic.apk
if($LASTEXITCODE){throw "verify"}


