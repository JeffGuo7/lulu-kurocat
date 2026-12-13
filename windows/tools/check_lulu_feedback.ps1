# Verify the rendered board, including the areas still visible below the hands.
# Run after render_preview.exe build_preview/frames/f skins/capybara.kurocat 270 240 demo
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$root = Join-Path $PSScriptRoot '../../build_preview/frames'
function Measure-LuluKeyLight([int]$frame, [int]$x, [int]$y, [int]$width, [int]$height) {
    $file = Join-Path $root ('f{0:d3}.png' -f $frame)
    $bmp = [Drawing.Bitmap]::new((Resolve-Path $file).Path)
    try {
        if ($bmp.Width -ne 540 -or $bmp.Height -ne 480) { throw 'Expected 540x480 frames' }
        $count = 0
        for ($row=$y; $row -lt $y+$height; $row++) {
            for ($col=$x; $col -lt $x+$width; $col++) {
                $color = $bmp.GetPixel($col,$row)
                if ($color.R -gt 200 -and $color.G -lt 160 -and $color.B -lt 60) { $count++ }
            }
        }
        return $count
    } finally { $bmp.Dispose() }
}
# L, space and A light different parts of the board.
foreach ($case in @(@(18,243,397),@(48,303,370),@(67,385,397))) {
    $frame,$x,$y = $case
    $key = Measure-LuluKeyLight $frame ($x-8) ($y-5) 17 12
    $front = Measure-LuluKeyLight $frame ($x-12) 434 25 8
    $rest = Measure-LuluKeyLight 179 ($x-12) 434 25 8
    Write-Output "frame=$frame cap=$key strip=$front released=$rest"
    if ($key -lt 16 -or $front -lt 12 -or $rest -gt 3) { throw "Missing or stuck key feedback at frame $frame" }
}
