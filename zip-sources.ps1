# Use the same pinned minizip reader for Wii and Apple Silicon builds.
$cache="G:/Codex/Cache/TamaDesk-and-Friends"
$zroot="$cache/zlib-1.3.1"
if(!(Test-Path "$zroot/contrib/minizip/unzip.c")){
 New-Item -ItemType Directory -Force $cache|Out-Null
 $archive="$cache/zlib-1.3.1.tar.gz"
 Invoke-WebRequest 'https://zlib.net/fossils/zlib-1.3.1.tar.gz' -OutFile $archive
 if((Get-FileHash $archive).Hash -ne '9A93B2B7DFDAC77CEBA5A558A580E74667DD6FEDE4585B91EEFB60F03B72DF23'){throw 'zlib checksum'}
 tar.exe -xf $archive -C $cache
 if($LASTEXITCODE){throw 'zlib extraction'}
}
$zipSources=@("-I$zroot","-I$zroot/contrib","-DNOCRYPT","-DUSE_FILE32API")
$zipSources+=@('adler32','crc32','inflate','inftrees','inffast','zutil','contrib/minizip/ioapi','contrib/minizip/unzip')|ForEach-Object {"$zroot/$_.c"}
