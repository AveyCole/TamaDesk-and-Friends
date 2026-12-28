param([Parameter(Mandatory=$true)][string]$Archive)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$dir=if(Test-Path -LiteralPath "$PSScriptRoot\apps\PocketTama\boot.dol"){"$PSScriptRoot\apps\PocketTama"}else{"$PSScriptRoot\3ds\PocketV3"}
if(!(Test-Path -LiteralPath $dir)){throw "Extract the whole kit first."}
$zip=[IO.Compression.ZipFile]::OpenRead($Archive)
try{
 $index=@{}
 foreach($entry in $zip.Entries){
  if($entry.Length -notin @(12288,16384,524288,4194304,8386560,8388608)){continue}
  $st=$entry.Open()
  try{$index[(Get-FileHash -InputStream $st -Algorithm SHA256).Hash]=$entry}finally{$st.Dispose()}
 }
 foreach($row in (Get-Content "$PSScriptRoot\models.csv")){
 $n,$digest=$row.Split(',')
 if($n -notmatch '^[A-Za-z0-9+!_-]+\.bin$'){throw 'Invalid ROM name'}
 $entry=$index[$digest]
 if(!$entry){continue}
 $dest=Join-Path $dir $n
 if(!(Test-Path -LiteralPath $dest)){[IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$dest,$false)}
 if((Get-FileHash -LiteralPath $dest).Hash -ne $digest){throw "Unexpected existing file $n. Left unchanged."}
 Write-Output "Ready   $n"
 }
}finally{$zip.Dispose()}
Write-Output "Prepared $dir. Copy its parent folder to your SD card root."
