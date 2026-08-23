# Generates assets/images/ICON0.PNG, the 144x80 icon the PSP XMB and PPSSPP
# show for the game. Run only when the artwork changes; the PNG is committed.
#
#   powershell -ExecutionPolicy Bypass -File tools/gen_icon.ps1
#
# The wordmark uses DejaVu Sans Mono, whose Bitstream Vera licence permits
# redistributing rendered output. Only substitute a font you may redistribute -
# the result is committed and shipped inside EBOOT.PBP.
param(
    [string]$Out = (Join-Path $PSScriptRoot "..\assets\images\ICON0.PNG"),
    [string]$FontName = "DejaVu Sans Mono"
)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

# GDI+ silently substitutes a default face for an unknown family, which would
# quietly bake the wrong (possibly non-redistributable) font into the icon.
$installed = New-Object System.Drawing.Text.InstalledFontCollection
if (-not ($installed.Families | Where-Object { $_.Name -eq $FontName })) {
    throw "Font '$FontName' is not installed; refusing to substitute silently."
}

$w = 144; $h = 80
$bmp = New-Object System.Drawing.Bitmap $w, $h, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit

# Dark background matching the Neon theme.
$bg = New-Object System.Drawing.Drawing2D.LinearGradientBrush(
        (New-Object System.Drawing.Point 0,0), (New-Object System.Drawing.Point 0,$h),
        [System.Drawing.Color]::FromArgb(255, 14, 18, 34),
        [System.Drawing.Color]::FromArgb(255, 4, 5, 12))
$g.FillRectangle($bg, 0, 0, $w, $h)

# Faint grid.
$gridPen = New-Object System.Drawing.Pen ([System.Drawing.Color]::FromArgb(38, 60, 90, 130)), 1
for ($x = 0; $x -lt $w; $x += 12) { $g.DrawLine($gridPen, $x, 0, $x, $h) }
for ($y = 0; $y -lt $h; $y += 12) { $g.DrawLine($gridPen, 0, $y, $w, $y) }

# Snake body: a short L-shaped run of rounded cells, head brightest.
$cells = @(@(2,4), @(3,4), @(4,4), @(5,4), @(5,3), @(5,2), @(6,2), @(7,2))
$cell = 12
for ($i = 0; $i -lt $cells.Count; $i++) {
    $t = $i / [double]($cells.Count - 1)
    $isHead = ($i -eq $cells.Count - 1)
    $col = if ($isHead) {
        [System.Drawing.Color]::FromArgb(255, 120, 255, 200)
    } else {
        [System.Drawing.Color]::FromArgb(255, [int](0 + 40*$t), [int](170 + 40*$t), [int](140 + 20*$t))
    }
    $brush = New-Object System.Drawing.SolidBrush $col
    $x = $cells[$i][0] * $cell + 6
    $y = $cells[$i][1] * $cell + 4
    $g.FillRectangle($brush, $x, $y, $cell, $cell)
    $brush.Dispose()
}

# Food.
$food = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 255, 70, 120))
$g.FillEllipse($food, (9*$cell + 9), (2*$cell + 7), 7, 7)
$food.Dispose()

# Wordmark.
$font = New-Object System.Drawing.Font($FontName, 15, [System.Drawing.FontStyle]::Bold, [System.Drawing.GraphicsUnit]::Pixel)
$white = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 235, 245, 255))
$accent = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 0, 230, 245))
$g.DrawString("PSP", $font, $accent, 5, 6)
$g.DrawString("SNAKE", $font, $white, 40, 6)

$g.Dispose()
$dir = Split-Path $Out
if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Force -Path $dir | Out-Null }
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
Write-Output "Wrote $Out"
