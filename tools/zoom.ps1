# Crops a region of a PSP screenshot and magnifies it with nearest-neighbour
# scaling, so individual pixels stay inspectable.
#
#   powershell -File tools/zoom.ps1 -In shot.png -Out zoom.png -X 0 -Y 40 -W 240 -H 130
param(
    [Parameter(Mandatory=$true)][string]$In,
    [Parameter(Mandatory=$true)][string]$Out,
    [int]$X = 0, [int]$Y = 0, [int]$W = 480, [int]$H = 272,
    [int]$Zoom = 3
)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

$src = [System.Drawing.Image]::FromFile((Resolve-Path $In).Path)
# Screenshots come back at 2x the PSP resolution; work in source pixels.
$sx = $src.Width / 480.0
$crop = New-Object System.Drawing.Rectangle ([int]($X*$sx)), ([int]($Y*$sx)), ([int]($W*$sx)), ([int]($H*$sx))
$dst = New-Object System.Drawing.Bitmap ($W*$Zoom), ($H*$Zoom)
$g = [System.Drawing.Graphics]::FromImage($dst)
$g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
$g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
$g.DrawImage($src, (New-Object System.Drawing.Rectangle 0,0,($W*$Zoom),($H*$Zoom)), $crop, [System.Drawing.GraphicsUnit]::Pixel)
$g.Dispose()
$dst.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$dst.Dispose(); $src.Dispose()
Write-Output "OK: $Out"
