# Draw each size from geometry, with wider details at small tray sizes.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
function Draw-SidekickShape($g,$brush,[float]$x,[float]$y,[float]$width,[float]$height,[float]$r) {
    $d=$r*2
    $path=[Drawing.Drawing2D.GraphicsPath]::new()
    try {
        $path.AddArc($x,$y,$d,$d,180,90)
        $path.AddArc(($x+$width-$d),$y,$d,$d,270,90)
        $path.AddArc(($x+$width-$d),($y+$height-$d),$d,$d,0,90)
        $path.AddArc($x,($y+$height-$d),$d,$d,90,90)
        $path.CloseFigure()
        $g.FillPath($brush,$path)
    } finally { $path.Dispose() }
}
$ink=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(16,30,53))
$white=[Drawing.Brushes]::White
$sizes=16,20,24,32,40,48,64,96,128,256
$frames=foreach($n in $sizes) {
    $big=[Drawing.Bitmap]::new(($n*4),($n*4))
    $g=[Drawing.Graphics]::FromImage($big)
    $g.SmoothingMode='AntiAlias'
    $g.ScaleTransform(($n/4.0),($n/4.0))
    $orange=[Drawing.Drawing2D.LinearGradientBrush]::new([Drawing.PointF]::new(6,1),[Drawing.PointF]::new(12,15),[Drawing.Color]::FromArgb(255,202,37),[Drawing.Color]::FromArgb(255,76,12))
    Draw-SidekickShape $g $ink 2 0 13 16 6
    Draw-SidekickShape $g $orange 3 1 11 14 5
    $g.FillRectangle($ink,8,0,1,7)
    $g.FillRectangle($ink,3,6.8,11,1)
    Draw-SidekickShape $g $ink 6.6 1.6 3.8 5 1.85
    Draw-SidekickShape $g $white 7.6 2.55 1.8 3.1 0.88
    Draw-SidekickShape $g $ink 0.3 4.9 4.7 8.2 2.1
    foreach($y in 6.0,9.6) { Draw-SidekickShape $g $white 1.4 $y 2.45 2.45 0.95 }
    if ($n -ge 32) {
        Draw-SidekickShape $g $white 7.3 12.9 2.5 0.75 0.37
    }
    $g.Dispose(); $orange.Dispose()
    $bmp=[Drawing.Bitmap]::new($n,$n)
    $scale=[Drawing.Graphics]::FromImage($bmp)
    $scale.InterpolationMode='HighQualityBicubic'
    $scale.PixelOffsetMode='Half'
    $scale.DrawImage($big,0,0,$n,$n)
    $scale.Dispose(); $big.Dispose()
    $ms=[IO.MemoryStream]::new()
    $bmp.Save($ms,[Drawing.Imaging.ImageFormat]::Png)
    [pscustomobject]@{ Size=$n; Bytes=$ms.ToArray() }
    $bmp.Dispose(); $ms.Dispose()
}
$ink.Dispose()
$w=[IO.BinaryWriter]::new([IO.File]::Create((Join-Path $PSScriptRoot '..\work\sidekick.ico')))
try {
    $w.Write([uint16]0); $w.Write([uint16]1); $w.Write([uint16]$sizes.Count)
    $offset=6+16*$sizes.Count
    foreach ($frame in $frames) {
        $side=[byte]($frame.Size%256)
        $w.Write($side); $w.Write($side); $w.Write([uint16]0)
        $w.Write([uint16]1); $w.Write([uint16]32)
        $w.Write([int]$frame.Bytes.Length); $w.Write([int]$offset)
        $offset+=$frame.Bytes.Length
    }
    foreach ($frame in $frames) { $w.Write([byte[]]$frame.Bytes) }
} finally { $w.Dispose() }
