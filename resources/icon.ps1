Add-Type -AssemblyName System.Drawing
$images=foreach($size in 16,24,32,48,64,128,256) {
 $bitmap=[Drawing.Bitmap]::new($size,$size)
 $g=[Drawing.Graphics]::FromImage($bitmap)
 $g.SmoothingMode='AntiAlias'
 $g.ScaleTransform($size/64.0,$size/64.0)
 $bg=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(21,36,44))
 $green=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(135,244,186))
 $g.FillEllipse($bg,0,0,64,64)
 $g.FillRectangle($green,14,31,8,15)
 $g.FillRectangle($green,28,16,8,30)
 $g.FillRectangle([Drawing.Brushes]::White,42,24,8,22)
 $ms=[IO.MemoryStream]::new()
 $bitmap.Save($ms,[Drawing.Imaging.ImageFormat]::Png)
 [PSCustomObject]@{size=$size;bytes=$ms.ToArray()}
 $ms.Dispose();$g.Dispose();$bitmap.Dispose();$green.Dispose();$bg.Dispose()
}
$out=[IO.BinaryWriter]::new([IO.File]::Create((Join-Path $PSScriptRoot 'monitor.ico')))
$out.Write([uint16]0);$out.Write([uint16]1);$out.Write([uint16]$images.Count)
$offset=6+16*$images.Count
foreach($i in $images) {
 $out.Write([byte]($i.size%256));$out.Write([byte]($i.size%256));$out.Write([uint16]0);$out.Write([uint16]1);$out.Write([uint16]32);$out.Write([int]$i.bytes.Length);$out.Write([int]$offset)
 $offset+=$i.bytes.Length
}
foreach($i in $images){$out.Write([byte[]]$i.bytes)}
$out.Dispose()
