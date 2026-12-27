param([string]$build)
Add-Type -AssemblyName System.Drawing
foreach($theme in 0..3){
$canvas=[Drawing.Bitmap]::new(400,240)
$g=[Drawing.Graphics]::FromImage($canvas)
$g.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
$g.PixelOffsetMode=[Drawing.Drawing2D.PixelOffsetMode]::HighQuality
function Place-Art($name,$x,$y,$w,$sx=0,$sy=0,$sw=0,$sh=0){
 $im=[Drawing.Image]::FromFile("$PSScriptRoot\art\$name.png")
 if(!$sw){$sw=$im.Width;$sh=$im.Height}
 $h=[int][Math]::Round($w*$sh/$sw)
 $g.DrawImage($im,[Drawing.Rectangle]::new($x,$y,$w,$h),$sx,$sy,$sw,$sh,[Drawing.GraphicsUnit]::Pixel)
 $im.Dispose()
}
$g.FillRectangle(([Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(255,225,234))),0,0,80,240)
$g.FillRectangle(([Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(255,225,234))),320,0,80,240)
if($theme -eq 0){
Place-Art bg_mv_left_pc 4 1 72 37 2360 266 210
Place-Art img_04 5 60 69
Place-Art img_03 5 122 69
Place-Art img_08 14 186 52
Place-Art img_07 328 6 64
Place-Art img_09 329 88 62
Place-Art img_10 334 169 52
Place-Art bg_chara_left 4 107 25 78 480 78 80
Place-Art bg_chara_right 373 147 23 145 302 76 78
Place-Art bg_chara_left 369 72 25 122 136 131 96
Place-Art bg_chara_right 46 173 16 95 53 83 69
}else{
 if($theme -eq 1){
 $g.Clear([Drawing.Color]::FromArgb(221,248,239))
 Place-Art img_cherry 22 7 38
 Place-Art img_07 10 52 60
 Place-Art img_bread 24 132 32
 Place-Art img_08 8 173 64
 Place-Art img_03 325 12 70
 Place-Art img_04 326 89 68
 Place-Art img_10 331 152 58
 }elseif($theme -eq 2){
 $g.Clear([Drawing.Color]::FromArgb(237,228,255))
 Place-Art img_11 6 12 68
 Place-Art img_06 4 94 72
 Place-Art img_09 9 160 62
 Place-Art img_05 331 9 58
 Place-Art img_08 329 94 62
 Place-Art img_03 325 166 70
 }else{
 $g.Clear([Drawing.Color]::FromArgb(255,240,208))
 Place-Art img_09 8 8 64
 Place-Art mametchi -8 72 96
 Place-Art img_04 4 178 72
 Place-Art img_10 330 8 60
 Place-Art img_07 329 87 62
 Place-Art img_11 325 170 70
 }
}
$g.Dispose()
$tag=if($theme -eq 0){''}else{"$theme"}
$canvas.Save("$build\Bezel$tag.png",[Drawing.Imaging.ImageFormat]::Png)
$bin=[IO.BinaryWriter]::new([IO.File]::Create("$build\romfs\bezel$tag.rgb"))
foreach($x in ((0..79)+(320..399))){foreach($y in 239..0){
 $px=$canvas.GetPixel($x,$y)
 $bin.Write([uint16]((([int]$px.R -shr 3) -shl 11) -bor (([int]$px.G -shr 2) -shl 5) -bor ([int]$px.B -shr 3)))
}}
$bin.Close()
$canvas.Dispose()




}
