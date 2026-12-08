# Makes assets\spanly.ico, the Windows icon (spanly.exe's, the tray's and the video window's), from
# assets\mac-icon-1024.png: the rounded square, without the Mac icon's margin and shadow, at each
# size Windows asks for (16 to 48 for the tray and menus at 100-300% scaling, 64 and 256 for
# Explorer), each stored as a PNG. Run it again when the artwork changes; the .ico is committed.
#
# Usage: scripts/windows/make-icon.ps1
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$source = [Drawing.Image]::FromFile((Join-Path $root 'assets\mac-icon-1024.png'))
# The rounded square in the 1024 px artwork, a little inside its edge so no shadow shows. Up to
# 32 px (the tray, menus), closer in on the laptop and tablet, so they stay big enough to make out.
$square = [Drawing.Rectangle]::new(100, 100, 824, 824)
$close = [Drawing.Rectangle]::new(176, 176, 672, 672)
$sizes = 16, 20, 24, 32, 40, 48, 64, 256

$images = foreach ($size in $sizes) {
  $bitmap = [Drawing.Bitmap]::new($size, $size, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
  $g = [Drawing.Graphics]::FromImage($bitmap)
  $g.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
  $g.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality
  $g.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::HighQuality
  $g.CompositingQuality = [Drawing.Drawing2D.CompositingQuality]::HighQuality
  $attributes = [Drawing.Imaging.ImageAttributes]::new()
  $attributes.SetWrapMode([Drawing.Drawing2D.WrapMode]::TileFlipXY) # no dark fringe at the edges
  if ($size -le 32) {
    # Drawn through a rounded square of its own, as the artwork's corners are cropped away.
    $flat = [Drawing.Bitmap]::new($size, $size, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $f = [Drawing.Graphics]::FromImage($flat)
    $f.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $f.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $f.DrawImage($source, [Drawing.Rectangle]::new(0, 0, $size, $size), $close.X, $close.Y,
      $close.Width, $close.Height, [Drawing.GraphicsUnit]::Pixel, $attributes)
    $f.Dispose()
    $d = [Math]::Max(4, [Math]::Round($size * 0.4)) # corner diameter
    $e = $size - 0.5
    $path = [Drawing.Drawing2D.GraphicsPath]::new()
    $path.AddArc(0, 0, $d, $d, 180, 90); $path.AddArc($e - $d, 0, $d, $d, 270, 90)
    $path.AddArc($e - $d, $e - $d, $d, $d, 0, 90); $path.AddArc(0, $e - $d, $d, $d, 90, 90)
    $path.CloseFigure()
    $g.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.FillPath([Drawing.TextureBrush]::new($flat), $path)
    $flat.Dispose()
  } else {
    $g.DrawImage($source, [Drawing.Rectangle]::new(0, 0, $size, $size), $square.X, $square.Y,
      $square.Width, $square.Height, [Drawing.GraphicsUnit]::Pixel, $attributes)
  }
  $g.Dispose()
  $stream = [IO.MemoryStream]::new()
  $bitmap.Save($stream, [Drawing.Imaging.ImageFormat]::Png)
  $bitmap.Dispose()
  , $stream.ToArray()
}
$source.Dispose()

# The .ico format: a header, one 16-byte entry per image, then the images.
$out = [IO.MemoryStream]::new()
$w = [IO.BinaryWriter]::new($out)
$w.Write([uint16]0); $w.Write([uint16]1); $w.Write([uint16]$sizes.Count)
$offset = 6 + 16 * $sizes.Count
for ($i = 0; $i -lt $sizes.Count; $i++) {
  $side = if ($sizes[$i] -ge 256) { 0 } else { $sizes[$i] } # 0 means 256
  $w.Write([byte]$side); $w.Write([byte]$side); $w.Write([byte]0); $w.Write([byte]0)
  $w.Write([uint16]1); $w.Write([uint16]32); $w.Write([uint32]$images[$i].Length); $w.Write([uint32]$offset)
  $offset += $images[$i].Length
}
foreach ($image in $images) { $w.Write($image) }
$w.Flush()
$ico = Join-Path $root 'assets\spanly.ico'
[IO.File]::WriteAllBytes($ico, $out.ToArray())
Write-Output "make-icon: $ico ($($out.Length) bytes, $($sizes -join ', ') px)"
