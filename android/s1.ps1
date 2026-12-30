param([string]$OutputDir)
$ErrorActionPreference="Stop"
if(!$env:ANDROID_NDK_HOME){$env:ANDROID_NDK_HOME="$env:ANDROID_HOME\ndk\27.2.12479018"}
$cc="$env:ANDROID_NDK_HOME\toolchains\llvm\prebuilt\windows-x86_64\bin\clang.exe"
$files=(Get-ChildItem "$PSScriptRoot\..\3ds\s1\*.c").FullName
$more=@("extended/machine.c","extended/extra.c","extended/pix/pix_audio.c","extended/pix/pix_cpu.c","extended/pix/pix_hw.c","extended/pix/pix_ppu.c","extended/pix/pix_state.c","extended/pix/pix_machine.c","extended/pix/pix_pchost.c") | ForEach-Object {Join-Path $PSScriptRoot ("../"+$_)}
foreach($abi in @("arm64-v8a","x86_64")){
 $target=if($abi -eq "x86_64"){"x86_64"}else{"aarch64"}
 $null=New-Item -ItemType Directory -Force "$OutputDir\$abi"
 & $cc "--target=$target-linux-android26" -O3 -fPIC -shared '-Wl,-z,max-page-size=16384' '-Wl,--no-undefined' -o "$OutputDir\$abi\libcolor.so" "$PSScriptRoot\colorjni.c" "$PSScriptRoot\..\wii\t18\t18soc.c" "$PSScriptRoot\..\wii\t18\t18cpu.c" -lm
 if($LASTEXITCODE){throw "ON / Meets build failed for $abi"}
 & $cc "--target=$target-linux-android26" -O3 -fPIC -shared '-Wl,-z,max-page-size=16384' '-Wl,--no-undefined' -o "$OutputDir\$abi\libs1.so" "$PSScriptRoot\s1jni.c" "$PSScriptRoot\..\3ds\s1port.c" @files @more -lm
 if($LASTEXITCODE){throw "S1 build failed for $abi"}
 & $cc "--target=$target-linux-android26" -O3 -fPIC -shared '-Wl,-z,max-page-size=16384' '-Wl,--no-undefined' -DT7_FASTRUN -DT7_VIDEO_CYCLES -o "$OutputDir\$abi\libv7.so" "$PSScriptRoot\v7jni.c" -lm
 if($LASTEXITCODE){throw "T7 build failed for $abi"}
 & $cc "--target=$target-linux-android26" -O3 -fPIC -shared '-Wl,-z,max-page-size=16384' '-Wl,--no-undefined' -fvisibility=hidden -o "$OutputDir\$abi\libsmart.so" "$PSScriptRoot\smartjni.c" "$PSScriptRoot\..\extended\smart\unsp_core.c" -lm
 if($LASTEXITCODE){throw "Smart build failed for $abi"}
 & $cc "--target=$target-linux-android26" -O3 -fPIC -shared '-Wl,-z,max-page-size=16384' '-Wl,--no-undefined' -fvisibility=hidden -o "$OutputDir\$abi\libura.so" "$PSScriptRoot\urajni.c" "$PSScriptRoot\..\v3cpu.c" -lm
 if($LASTEXITCODE){throw "Uratama build failed for $abi"}
 & $cc "--target=$target-linux-android26" -O3 -fPIC -shared '-Wl,-z,max-page-size=16384' '-Wl,--no-undefined' -fvisibility=hidden -o "$OutputDir\$abi\libmini.so" "$PSScriptRoot\minijni.c" -lm
 if($LASTEXITCODE){throw "Mini build failed for $abi"}
 $base=Join-Path $PSScriptRoot ".."
 & $cc "--target=$target-linux-android26" -O3 -fPIC -shared -fvisibility=hidden '-Wl,-Bsymbolic' '-Wl,-z,max-page-size=16384' '-Wl,--no-undefined' -DT7_FASTRUN -DT7_VIDEO_CYCLES -o "$OutputDir\$abi\libcareextra.so" "$PSScriptRoot\careextra.c" "$base\v7\bridge.c" "$base\extended\smart_bridge.c" "$base\extended\smart\unsp_core.c" "$base\ura.c" "$base\v3cpu.c" "$base\mini.c" -lm
 if($LASTEXITCODE){throw "Extra background cores failed for $abi"}
 $classic=@("bridge","tamalib","cpu","hw") | ForEach-Object {Join-Path $base "classic/$_.c"}
 & $cc "--target=$target-linux-android26" -O3 -fPIC -shared -fvisibility=hidden '-Wl,-Bsymbolic' '-Wl,-z,max-page-size=16384' '-Wl,--no-undefined' -DV1_TS_EXACT -DV1_REGB -DV1_BZ_HW -DV1_K1_PULL -o "$OutputDir\$abi\libcare.so" "$PSScriptRoot\care.c" "$base\wii\t18\t18soc.c" "$base\wii\t18\t18cpu.c" @classic "$base\3ds\s1port.c" @files @more -lm
 if($LASTEXITCODE){throw "Background core build failed for $abi"}

}
& "$PSScriptRoot/wave.ps1" $OutputDir
