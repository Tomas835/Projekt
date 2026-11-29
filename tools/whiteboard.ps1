# whiteboard.ps1 - author: Tomas Vyletal (vyl0034)
# Parts of this file were generated or edited with AI assistance (Claude, Anthropic).
param([string]$src, [string]$dst)
Add-Type -AssemblyName System.Drawing

$img = [System.Drawing.Image]::FromFile($src)
$bmp = New-Object System.Drawing.Bitmap $img.Width, $img.Height, ([System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.DrawImage($img, 0, 0, $img.Width, $img.Height)
$img.Dispose()
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAliasGridFit

# board writing area in the texture (front face uv: u 0..1, v 0..0.568 -> rows 884..2046)
$ox = 40; $oy = 900; $W = 1970; $H = 1130
$g.TranslateTransform($ox, $oy)

$blue  = [System.Drawing.Color]::FromArgb(255, 20, 50, 150)
$black = [System.Drawing.Color]::FromArgb(255, 25, 25, 30)
$red   = [System.Drawing.Color]::FromArgb(255, 200, 30, 30)
$green = [System.Drawing.Color]::FromArgb(255, 20, 130, 50)
$orange= [System.Drawing.Color]::FromArgb(255, 220, 120, 0)

function Font($size, $bold) {
    $style = if ($bold) { [System.Drawing.FontStyle]::Bold } else { [System.Drawing.FontStyle]::Regular }
    New-Object System.Drawing.Font('Segoe Print', [single]$size, $style, [System.Drawing.GraphicsUnit]::Pixel)
}
function Brush($c) { New-Object System.Drawing.SolidBrush $c }
function Pen($c, $w) {
    $p = New-Object System.Drawing.Pen $c, ([single]$w)
    $p.StartCap = [System.Drawing.Drawing2D.LineCap]::Round
    $p.EndCap = [System.Drawing.Drawing2D.LineCap]::Round
    $p
}
function Arrow($c, $w) {
    $p = Pen $c $w
    $p.CustomEndCap = New-Object System.Drawing.Drawing2D.AdjustableArrowCap 5, 6
    $p
}
# text made of segments: @(text, mode) mode 0 = normal, 1 = subscript, 2 = superscript
function Rich($segments, $x, $y, $size, $color) {
    $brush = Brush $color
    $big = Font $size $false
    $small = Font ($size * 0.6) $false
    $fmt = [System.Drawing.StringFormat]::GenericTypographic
    foreach ($s in $segments) {
        $text = $s[0]; $mode = $s[1]
        if ($mode -eq 0) { $f = $big; $dy = 0 } elseif ($mode -eq 1) { $f = $small; $dy = $size * 0.55 } else { $f = $small; $dy = -$size * 0.05 }
        $g.DrawString($text, $f, $brush, [single]$x, [single]($y + $dy), $fmt)
        $x += $g.MeasureString($text, $f, 2000, $fmt).Width + 2
    }
    return $x
}

# --- title
$g.DrawString("ZPG – Phongův osvětlovací model", (Font 70 $true), (Brush $blue), 20, 0)
$g.DrawLine((Pen $blue 5), 25, 108, 1240, 112)

# --- Phong equation
$seg = @(@('I = I',0),@('a',1),@(' k',0),@('a',1),@(' + ',0),@([string][char]0x03A3,0),@(' ( I',0),@('d',1),@(' k',0),@('d',1),
         @(' (N',0),@([string][char]0x00B7,0),@('L) + I',0),@('s',1),@(' k',0),@('s',1),@(' (R',0),@([string][char]0x00B7,0),@('V)',0),@('h',2),@(' )',0))
[void](Rich $seg 30 150 62 $black)
$g.DrawString("ambientní        difúzní (Lambert)        zrcadlová složka", (Font 34 $false), (Brush $green), 150, 245)

# --- vector diagram (left half)
$cx = 470; $cy = 900
$g.DrawLine((Pen $black 6), 90, $cy, 860, $cy)                       # surface
for ($i = 100; $i -lt 860; $i += 40) { $g.DrawLine((Pen $black 3), $i, $cy, $i - 25, $cy + 30) }   # hatching
$len = 330
$a = [math]::PI / 180
$Lx = $cx - $len * [math]::Sin(40 * $a); $Ly = $cy - $len * [math]::Cos(40 * $a)
$Rx = $cx + $len * [math]::Sin(40 * $a); $Ry = $Ly
$Vx = $cx + $len * [math]::Sin(65 * $a); $Vy = $cy - $len * [math]::Cos(65 * $a)
$g.DrawLine((Arrow $green 9), $cx, $cy, $cx, $cy - $len - 20)        # N
$g.DrawLine((Arrow $orange 9), $cx, $cy, [single]$Lx, [single]$Ly)   # L
$g.DrawLine((Arrow $red 9), $cx, $cy, [single]$Rx, [single]$Ry)      # R
$g.DrawLine((Arrow $blue 9), $cx, $cy, [single]$Vx, [single]$Vy)     # V
$lab = Font 60 $true
$g.DrawString("N", $lab, (Brush $green), $cx - 25, $cy - $len - 110)
$g.DrawString("L", $lab, (Brush $orange), [single]($Lx - 70), [single]($Ly - 60))
$g.DrawString("R", $lab, (Brush $red), [single]($Rx - 10), [single]($Ry - 95))
$g.DrawString("V", $lab, (Brush $blue), [single]($Vx - 20), [single]($Vy + 10))
# light source + eye
$g.DrawEllipse((Pen $orange 6), [single]($Lx - 120), [single]($Ly - 120), 80, 80)
for ($k = 0; $k -lt 8; $k++) { $t = $k * 45 * $a; $bx = $Lx - 80; $by = $Ly - 80
    $g.DrawLine((Pen $orange 4), [single]($bx + 50 * [math]::Cos($t)), [single]($by + 50 * [math]::Sin($t)), [single]($bx + 70 * [math]::Cos($t)), [single]($by + 70 * [math]::Sin($t))) }
$ex = $Vx + 130; $ey = $Vy - 30
$g.DrawArc((Pen $blue 5), [single]($ex - 50), [single]($ey - 30), 100, 60, 200, 140)
$g.DrawArc((Pen $blue 5), [single]($ex - 50), [single]($ey - 30), 100, 60, 20, 140)
$g.FillEllipse((Brush $blue), [single]($ex - 14), [single]($ey - 14), 28, 28)
# angles
$g.DrawArc((Pen $black 4), $cx - 120, $cy - 120, 240, 240, 230, 50)
$g.DrawArc((Pen $black 4), $cx - 150, $cy - 150, 300, 300, 270, 50)
$g.DrawString([string][char]0x03B8, (Font 48 $false), (Brush $black), $cx - 95, $cy - 210)
$g.DrawString([string][char]0x03B8, (Font 48 $false), (Brush $black), $cx + 40, $cy - 230)
$g.DrawString("P", (Font 50 $true), (Brush $black), $cx - 20, $cy + 30)

# --- right half: reflection, Blinn, transformations
$x0 = 1010
[void](Rich @(@('R = 2 (N',0),@([string][char]0x00B7,0),@('L) N - L',0)) $x0 340 54 $red)
$g.DrawString('Blinn: H = (L + V) / |L + V|', (Font 46 $false), (Brush $blue), $x0, 420)
[void](Rich @(@('normála: N',0),@("'",0),@(' = (M',0),@('-1',2),@(')',0),@('T',2),@(' N',0)) $x0 495 46 $green)

$g.DrawString("gl_Position = P " + [char]0x00B7 + " V " + [char]0x00B7 + " M " + [char]0x00B7 + " v", (Font 46 $true), (Brush $black), $x0, 585)
# 4x4 translation matrix * vector
$mf = Font 40 $false
$mb = Brush $black
$rows = @(@('1','0','0','tx'),@('0','1','0','ty'),@('0','0','1','tz'),@('0','0','0','1'))
$vec = @('x','y','z','1')
$res = @('x+tx','y+ty','z+tz','1')
$top = 690; $rh = 78
function Bracket($x, $y, $h, $left) {
    $p = Pen $black 5
    $d = if ($left) { 18 } else { -18 }
    $g.DrawLine($p, $x, $y, $x, $y + $h); $g.DrawLine($p, $x, $y, $x + $d, $y); $g.DrawLine($p, $x, $y + $h, $x + $d, $y + $h)
}
$mx = $x0
Bracket $mx $top ($rh * 4) $true
for ($r = 0; $r -lt 4; $r++) { for ($c = 0; $c -lt 4; $c++) { $g.DrawString($rows[$r][$c], $mf, $mb, $mx + 22 + $c * 70, $top + $r * $rh) } }
Bracket ($mx + 320) $top ($rh * 4) $false
$g.DrawString([string][char]0x00B7, (Font 60 $true), $mb, $mx + 335, $top + 120)
$vx = $mx + 385
Bracket $vx $top ($rh * 4) $true
for ($r = 0; $r -lt 4; $r++) { $g.DrawString($vec[$r], $mf, $mb, $vx + 25, $top + $r * $rh) }
Bracket ($vx + 80) $top ($rh * 4) $false
$g.DrawString("=", (Font 60 $true), $mb, $vx + 100, $top + 115)
$rx = $vx + 170
Bracket $rx $top ($rh * 4) $true
for ($r = 0; $r -lt 4; $r++) { $g.DrawString($res[$r], $mf, (Brush $red), $rx + 22, $top + $r * $rh) }
Bracket ($rx + 190) $top ($rh * 4) $false
$g.DrawString("posunutí (homogenní souřadnice)", (Font 34 $false), (Brush $green), $x0, $top + 4 * $rh + 15)

$g.DrawString("vyl0034", (Font 36 $true), (Brush $blue), 1780, 1060)

$g.Dispose()
$bmp.Save($dst, [System.Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
