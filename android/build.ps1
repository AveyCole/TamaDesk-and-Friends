$ErrorActionPreference="Stop"
$src=$PSScriptRoot
$b="G:\Codex\Builds\TamaDesk-and-Friends\android"
$env:TEMP=$env:TMP="G:\Codex\Temp\TamaDroidLocal"
$env:JAVA_HOME="$env:USERPROFILE\dev-tools\jdk-17.0.21.1+2"
$env:Path="$env:JAVA_HOME\bin;$env:Path"
$env:ANDROID_USER_HOME="G:\Codex\Cache\TamaDroidLocal"
$sdk=$env:ANDROID_HOME
$bt="$sdk\build-tools\36.0.0"
$jar="$sdk\platforms\android-36\android.jar"
$stage=Join-Path $b ("stage-"+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force "$stage\gen","$stage\classes"|Out-Null
Set-Location $stage
& "$bt\aapt.exe" package -f -m -J gen --custom-package org.pocketv3 -M "$src\AndroidManifest.xml" -S "$src\res" -I $jar
if($LASTEXITCODE){throw "resources"}
$files=(Get-ChildItem "$src\*.java").FullName
$libs=@("G:\Codex\Cache\PocketV3\okhttp-3.14.9.jar","G:\Codex\Cache\PocketV3\okio-1.17.5.jar")
javac -classpath ($libs -join ';') -encoding UTF-8 -source 8 -target 8 -bootclasspath "$jar;$bt\core-lambda-stubs.jar" -d classes @files "$src\v3\Main.java" "$src\classic\Main.java" "gen\org\pocketv3\R.java"
if($LASTEXITCODE){throw "javac"}
jar cf compiled.jar -C classes .
& "$bt\d8.bat" --lib $jar --min-api 26 --output . compiled.jar @libs
if($LASTEXITCODE){throw "d8"}
& "$bt\aapt.exe" package -f -M "$src\AndroidManifest.xml" -S "$src\res" -A "$src\assets" -I $jar -F raw.apk
if($LASTEXITCODE){throw "aapt"}
jar uf raw.apk classes.dex -C "$src" lib
if($LASTEXITCODE){throw "jar"}
& "$bt\zipalign.exe" -f 4 raw.apk aligned.apk
if($LASTEXITCODE){throw "align"}
Write-Output $stage
