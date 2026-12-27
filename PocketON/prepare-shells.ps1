$ErrorActionPreference='Stop'
$dest=Join-Path $env:CARGO_TARGET_DIR "device_shells"
New-Item -ItemType Directory -Force $dest|Out-Null
foreach($i in 4,2,0,12,10,8,3,6,1){
 ffmpeg -loglevel fatal -y -i "$PSScriptRoot\..\3ds\shells\$i.img" -frames:v 1 -s 660x660 -pix_fmt bgr24 -f rawvideo "$dest\$i.raw"
 if($LASTEXITCODE){throw 'Shell decode failed'}
}
$env:TAMA_SHELLS=$dest
