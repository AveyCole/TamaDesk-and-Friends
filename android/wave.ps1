param([string]$OutputDir)
$ErrorActionPreference="Stop"
$parent="G:/Codex/Cache/TamaDesk-and-Friends"
$uc="$parent/unicorn-2.1.4"
$w1="G:/Codex/Builds/TamaDesk-and-Friends/Wave1"
$null=New-Item -ItemType Directory -Force $parent,$w1
if(!(Test-Path "$uc/uc.c")){
 $archive="$uc.tar.gz"
 Invoke-WebRequest -Uri 'https://codeload.github.com/unicorn-engine/unicorn/tar.gz/refs/tags/2.1.4' -OutFile $archive
 if((Get-FileHash $archive).Hash -ne "EA8863F095A0136388694E5A6063AFD9BB7650E30243DD6251AF59C5CE5601F4"){throw 'Unexpected Unicorn source archive'}
 & tar.exe -xzf $archive -C $parent
 if($LASTEXITCODE){throw 'Unicorn source extraction failed'}
}
$croot=if($env:ANDROID_CMAKE_HOME){"$env:ANDROID_CMAKE_HOME/bin"}else{"$env:ANDROID_NDK_HOME/../../cmake/3.22.1/bin"}
$oldPath=$env:Path
$oldArgs=$env:MSYS2_ARG_CONV_EXCL
try{
 if(Test-Path "C:/devkitPro/msys2/usr/bin/sh.exe"){$env:Path="C:/devkitPro/msys2/usr/bin;"+$env:Path}
 $env:MSYS2_ARG_CONV_EXCL="*"
foreach($abi in "arm64-v8a","x86_64"){
 if((Test-Path "$w1/$abi/libunicorn.a") -and (Test-Path "$w1/$abi/libarm-softmmu.a") -and (Test-Path "$w1/$abi/libunicorn-common.a")){continue}
 & "$croot/cmake.exe" -G Ninja -S "$uc" -B "$w1/$abi" "-DCMAKE_TOOLCHAIN_FILE=$env:ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" "-DANDROID_ABI=$abi" -DANDROID_PLATFORM=android-26 -DCMAKE_BUILD_TYPE=Release -DUNICORN_ARCH=arm -DUNICORN_BUILD_TESTS=OFF -DUNICORN_LEGACY_STATIC_ARCHIVE=OFF -DUNICORN_INSTALL=OFF -DBUILD_SHARED_LIBS=OFF -DCMAKE_POSITION_INDEPENDENT_CODE=ON > "$w1/conf-$abi.log" 2>&1
 if($LASTEXITCODE){Get-Content "$w1/conf-$abi.log" -Tail 14;throw "Unicorn build failed for $abi"}
 & "$croot/cmake.exe" --build "$w1/$abi" -j 5 > "$w1/build-$abi.log" 2>&1
 if($LASTEXITCODE){Select-String -Path "$w1/build-$abi.log" -Pattern "error:"|Select-Object -First 5;throw "Unicorn build failed for $abi"}
 Get-ChildItem "$w1/$abi" -Filter '*.a'|Select-Object Name,Length
}
}finally{
 $env:Path=$oldPath
 $env:MSYS2_ARG_CONV_EXCL=$oldArgs
}
$cc="$env:ANDROID_NDK_HOME/toolchains/llvm/prebuilt/windows-x86_64/bin/clang.exe"
foreach($abi in @("arm64-v8a","x86_64")){
 $target=if($abi -eq "x86_64"){"x86_64"}else{"aarch64"}
 $objects=@("$w1/$abi/libunicorn.a","$w1/$abi/libunicorn-common.a","$w1/$abi/libarm-softmmu.a")
 & $cc "--target=$target-linux-android26" -O3 -shared -fPIC -fvisibility=hidden "-I$uc/include" '-Wl,-Bsymbolic' '-Wl,-z,max-page-size=16384' '-Wl,--no-undefined' '-Wl,--exclude-libs,ALL' '-Wl,-s' -o "$OutputDir/$abi/libwave.so" "$PSScriptRoot/wavejni.c" '-Wl,--start-group' @objects '-Wl,--end-group' -lz -lm -ldl -llog
 if($LASTEXITCODE){throw 'wave link'}
 Get-Item "$OutputDir/$abi/libwave.so"|Select-Object Name,Length
}

