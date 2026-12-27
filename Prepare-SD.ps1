param([Parameter(Mandatory=$true)][string]$Archive)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$dir=if(Test-Path -LiteralPath "$PSScriptRoot\apps\PocketTama\boot.dol"){"$PSScriptRoot\apps\PocketTama"}else{"$PSScriptRoot\3ds\PocketV3"}
if(!(Test-Path -LiteralPath $dir)){throw "Extract the whole kit first."}
$zip=[IO.Compression.ZipFile]::OpenRead($Archive)
try{
 foreach($row in (Get-Content "$PSScriptRoot\models.csv")){
 $n,$digest=$row.Split(',')
 if($n -notmatch '^[A-Za-z0-9]+\.bin$'){throw 'Invalid ROM name'}
 $entry=$zip.GetEntry($n)
 if(!$entry){Write-Warning "Missing $n";continue}
 $st=$entry.Open()
 try{$valid=(Get-FileHash -InputStream $st -Algorithm SHA256).Hash -eq $digest}finally{$st.Dispose()}
 if(!$valid){Write-Warning "Different ROM version for $n";continue}
 $dest=Join-Path $dir $n
 if(!(Test-Path -LiteralPath $dest)){[IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$dest,$false)}
 if((Get-FileHash -LiteralPath $dest).Hash -ne $digest){throw "Unexpected existing file $n. Left unchanged."}
 Write-Output "Ready   $n"
 }
}finally{$zip.Dispose()}
Write-Output "Prepared $dir. Copy its parent folder to your SD card root."
