param([switch]$Local)
$ErrorActionPreference="Stop"
$src=$PSScriptRoot
$flavor=if($Local){"local"}else{"link"}
$manifest=if($Local){"$src/local/AndroidManifest.xml"}else{"$src/AndroidManifest.xml"}
$v3=if($Local){"$src/local/Main.java"}else{"$src/v3/Main.java"}
$b="G:\Codex\Builds\TamaDesk-and-Friends\android"
$env:TEMP=$env:TMP="G:\Codex\Temp\TamaDesk-and-Friends"
$env:JAVA_HOME="$env:USERPROFILE\dev-tools\jdk-17.0.21.1+2"
$env:Path="$env:JAVA_HOME\bin;$env:Path"
$env:ANDROID_USER_HOME="G:\Codex\Cache\TamaDesk-and-Friends"
$sdk=$env:ANDROID_HOME
$bt="$sdk\build-tools\36.0.0"
$jar="$sdk\platforms\android-36\android.jar"
$stage=Join-Path $b ("stage-"+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force "$stage\gen","$stage\classes"|Out-Null
Set-Location $stage
& "$bt\aapt.exe" package -f -m -J gen --custom-package org.pocketv3 -M $manifest -S "$src\res" -I $jar
if($LASTEXITCODE){throw "resources"}
$files=@(Get-ChildItem "$src\*.java" | Where-Object { !$Local -or $_.Name -notin @("Friends.java","Alerts.java","PiSync.java") } | ForEach-Object {$_.FullName})
$files+="$src/$flavor/Features.java"
$libs=@("G:\Codex\Cache\PocketV3\okhttp-3.14.9.jar","G:\Codex\Cache\PocketV3\okio-1.17.5.jar")
if($Local){$libs=@()}
javac -classpath ((@("$stage/classes")+$libs) -join ';') -encoding UTF-8 -source 8 -target 8 -bootclasspath "$jar;$bt\core-lambda-stubs.jar" -d classes @files $v3 "$src\classic\Main.java" "gen\org\pocketv3\R.java"
if($LASTEXITCODE){throw "javac"}
jar cf compiled.jar -C classes .
& "$bt\d8.bat" --lib $jar --min-api 26 --output . compiled.jar @libs
if($LASTEXITCODE){throw "d8"}
& "$bt\aapt.exe" package -f -M $manifest -S "$src\res" -A "$src\assets" -I $jar -F raw.apk
if($LASTEXITCODE){throw "aapt"}
Copy-Item "$src/lib" "$stage/lib" -Recurse
& "$src/s1.ps1" "$stage/lib"
jar uf raw.apk classes.dex lib
if($LASTEXITCODE){throw "jar"}
& "$bt\zipalign.exe" -f 4 raw.apk aligned.apk
if($LASTEXITCODE){throw "align"}
Write-Output $stage
