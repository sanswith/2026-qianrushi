param(
    [string]$VsdxPath = '',
    [string]$PreviewPath = ''
)

$ErrorActionPreference = 'Stop'

$scriptDir = $PSScriptRoot
if ([string]::IsNullOrWhiteSpace($VsdxPath)) {
    $VsdxPath = Join-Path $scriptDir 'array_eddy_algorithm_flowchart.vsdx'
}
if ([string]::IsNullOrWhiteSpace($PreviewPath)) {
    $PreviewPath = Join-Path $scriptDir 'array_eddy_algorithm_flowchart_preview.png'
}

$pageW = 11.6
$pageH = 8.8

function X([double]$v) { $v }
function Y([double]$v) { $pageH - $v }

function U([string]$hexWords) {
    $sb = New-Object System.Text.StringBuilder
    foreach ($hex in ($hexWords -split ' ')) {
        if ([string]::IsNullOrWhiteSpace($hex)) { continue }
        [void]$sb.Append([char][Convert]::ToInt32($hex, 16))
    }
    $sb.ToString()
}

function Set-Cell($shape, [string]$cell, [string]$formula) {
    try {
        $shape.CellsU($cell).FormulaU = $formula
    } catch {
    }
}

function Style-Shape(
    $shape,
    [string]$fill,
    [string]$line,
    [double]$linePt = 0.8,
    [double]$round = 0.03
) {
    if ($fill -eq 'none') {
        Set-Cell $shape 'FillPattern' '0'
    } else {
        Set-Cell $shape 'FillPattern' '1'
        Set-Cell $shape 'FillForegnd' $fill
    }

    if ($line -eq 'none') {
        Set-Cell $shape 'LinePattern' '0'
    } else {
        Set-Cell $shape 'LinePattern' '1'
        Set-Cell $shape 'LineColor' $line
        Set-Cell $shape 'LineWeight' "$linePt pt"
    }

    if ($round -gt 0) {
        Set-Cell $shape 'Rounding' ("$round in")
    }
}

function Set-Text(
    $shape,
    [string]$text,
    [double]$size = 9.0,
    [bool]$bold = $false,
    [int]$align = 1
) {
    $shape.Text = $text
    Set-Cell $shape 'Char.Size' "$size pt"
    Set-Cell $shape 'Char.Color' 'RGB(24,24,24)'
    Set-Cell $shape 'Para.HorzAlign' ([string]$align)
    Set-Cell $shape 'VerticalAlign' '1'
    Set-Cell $shape 'TxtMarginLeft' '2 pt'
    Set-Cell $shape 'TxtMarginRight' '2 pt'
    Set-Cell $shape 'TxtMarginTop' '2 pt'
    Set-Cell $shape 'TxtMarginBottom' '2 pt'
    if ($bold) {
        Set-Cell $shape 'Char.Style' '1'
    } else {
        Set-Cell $shape 'Char.Style' '0'
    }
}

function Rect(
    [double]$x,
    [double]$y,
    [double]$w,
    [double]$h,
    [string]$text,
    [string]$fill,
    [string]$line,
    [double]$size,
    [bool]$bold,
    [double]$linePt,
    [double]$round
) {
    $shape = $script:Page.DrawRectangle($(X $x), $(Y ($y + $h)), $(X ($x + $w)), $(Y $y))
    Style-Shape $shape $fill $line $linePt $round
    if ($text -ne '') {
        Set-Text $shape $text $size $bold 1
    }
    return $shape
}

function Label(
    [double]$x,
    [double]$y,
    [double]$w,
    [double]$h,
    [string]$text,
    [double]$size = 8.0
) {
    $shape = Rect $x $y $w $h '' 'none' 'none' $size $false 0.0 0.0
    Set-Text $shape $text $size $false 1
    return $shape
}

function LineSeg(
    [double]$x1,
    [double]$y1,
    [double]$x2,
    [double]$y2,
    [string]$color = 'RGB(0,0,0)',
    [double]$linePt = 0.8,
    [bool]$arrow = $false
) {
    $shape = $script:Page.DrawLine($(X $x1), $(Y $y1), $(X $x2), $(Y $y2))
    Set-Cell $shape 'LineColor' $color
    Set-Cell $shape 'LineWeight' "$linePt pt"
    Set-Cell $shape 'LinePattern' '1'
    if ($arrow) {
        Set-Cell $shape 'EndArrow' '4'
    }
    return $shape
}

function Arrow([double]$x1, [double]$y1, [double]$x2, [double]$y2, [string]$color, [double]$linePt) {
    LineSeg -x1 $x1 -y1 $y1 -x2 $x2 -y2 $y2 -color $color -linePt $linePt -arrow $true | Out-Null
}

function BusV([double]$x, [double]$y1, [double]$y2, [string]$color, [double]$linePt = 0.78) {
    LineSeg -x1 $x -y1 $y1 -x2 $x -y2 $y2 -color $color -linePt $linePt | Out-Null
}

function BusH([double]$x1, [double]$x2, [double]$y, [string]$color, [double]$linePt = 0.78) {
    LineSeg -x1 $x1 -y1 $y -x2 $x2 -y2 $y -color $color -linePt $linePt | Out-Null
}

function Draw-Diagram() {
    $C = @{
        White = 'RGB(255,255,255)'
        Green = 'RGB(100,146,108)'
        GreenSoft = 'RGB(240,247,240)'
        Teal = 'RGB(97,150,161)'
        TealSoft = 'RGB(236,246,248)'
        Blue = 'RGB(92,126,199)'
        BlueSoft = 'RGB(241,245,255)'
        Orange = 'RGB(205,145,77)'
        OrangeSoft = 'RGB(252,245,235)'
        Purple = 'RGB(137,116,180)'
        PurpleSoft = 'RGB(246,242,252)'
        Red = 'RGB(187,97,83)'
        RedSoft = 'RGB(252,237,232)'
    }

    $L = @{
        Title = U '9635 5217 6DA1 6D41 68C0 6D4B 7B97 6CD5 63A5 53E3 6D41 7A0B 56FE'
        Anchor = U '7B97 6CD5 843D 70B9 FF1A 0056 0069 0065 0077 0053 0074 0061 0074 0065 0043 006F 006E 0074 0072 006F 006C 006C 0065 0072 003A 003A 0061 0070 0070 006C 0079 0046 0069 006C 0074 0065 0072 0054 006F 0046 0072 0061 006D 0065 0073 0028 0029'
        Reuse = U '63A5 53E3 590D 7528 FF1A 6CBF 7528 0020 0053 0069 0067 006E 0061 006C 0046 0069 006C 0074 0065 0072 0050 0072 006F 0063 0065 0073 0073 006F 0072 0020 5F00 5173 8BED 4E49'
        Live = U '5B9E 65F6 91C7 96C6 5E27 000A 0053 0065 0073 0073 0069 006F 006E 0044 0061 0074 0061 0053 0074 006F 0072 0065'
        Window = U '7A97 53E3 5E27 96C6 5408 0020 0072 0061 0077 0046 0072 0061 006D 0065 0073 000A 0072 0065 0061 0064 0057 0069 006E 0064 006F 0077 0046 0072 0061 006D 0065 0073 0028 0029'
        Imported = U '5386 53F2 5BFC 5165 5E27 000A 0049 006D 0070 006F 0072 0074 0065 0064 0053 0065 0073 0073 0069 006F 006E 0044 0061 0074 0061'
        Algo = U '0044 0065 0074 0065 0063 0074 0050 0061 0074 0074 0065 0072 006E 0020 7A97 53E3 7EA7 7B97 6CD5'
        Step1 = U '6570 636E 91CD 6392 000A 0046 0072 0061 006D 0065 0052 0065 0063 006F 0072 0064 0020 004E 00D7 0043 0020 002D 003E 0020 0064 0061 0074 0061 0043 004E 0020 0043 00D7 004E'
        Step2 = U '6761 4EF6 68C0 67E5 000A 5F00 5173 5F00 542F 0020 002F 0020 004E 003E 003D 0032 0030 0030 0020 002F 0020 0043 003E 003D 0031 0036'
        Step3 = U '5377 79EF 589E 5F3A 000A 56FA 5B9A 0020 0037 0020 70B9 0020 006B 0065 0072 006E 0065 006C'
        Step4 = U '6807 51C6 5DEE 7EDF 8BA1 000A 9010 901A 9053 0020 0073 0074 0064'
        Step5 = U '5019 9009 901A 9053 7B5B 9009 000A 006D 0065 0061 006E 006C 006F 0077 0020 002F 0020 0074 006F 0070 002D 006B 0020 0066 0061 006C 006C 0062 0061 0063 006B'
        Step6 = U '5CF0 578B 6A21 677F 5339 914D 000A 0033 0020 5CF0 0020 002F 0020 0034 0020 5CF0 0020 002B 0020 9608 503C 0020 002B 0020 95F4 9694 0020 0033 007E 0038 0030'
        Step7 = U '7F3A 9677 533A 95F4 5408 5E76 000A 006D 0065 0072 0067 0065 005F 006F 0076 0065 0072 006C 0061 0070 0070 0069 006E 0067 005F 0069 006E 0074 0065 0072 0076 0061 006C 0073 0028 0029'
        Step8 = U '539F 59CB 7247 6BB5 56DE 8D34 000A 0044 0043 0020 5339 914D 0020 002B 0020 0048 0061 006E 006E 0020 4EA4 53C9 6DE1 5316'
        Fallback = U '5173 95ED 5F00 5173 6216 6761 4EF6 4E0D 8DB3 000A 0064 0069 0073 0070 006C 0061 0079 0046 0072 0061 006D 0065 0073 0020 003D 0020 0072 0061 0077 0046 0072 0061 006D 0065 0073'
        Output = U '0064 0069 0073 0070 006C 0061 0079 0046 0072 0061 006D 0065 0073 0020 002F 0020 006F 0075 0074 0070 0075 0074 0043 004E 005B 0063 0068 005D 005B 0074 005D 000A 56FE 4E8C 4E0E 0020 0043 0020 626B 8054 52A8 6570 636E'
        Plot1 = U '56FE 4E00 0020 539F 59CB 66F2 7EBF 000A 59CB 7EC8 663E 793A 0020 0072 0061 0077 0046 0072 0061 006D 0065 0073'
        Plot2 = U '56FE 4E8C 0020 7279 5F81 8D8B 52BF 56FE 000A 0070 0061 0074 0074 0065 0072 006E 0050 006C 006F 0074 0074 0065 0072'
        Plot3 = U '56FE 4E09 0020 0043 0020 626B 56FE 000A 0063 0073 0063 0061 006E 0057 0069 0064 0067 0065 0074'
        Note = U '8865 5145 FF1A 006F 006E 0046 0072 0061 006D 0065 0052 0065 0063 0065 0069 0076 0065 0064 0028 0029 0020 7684 5B9E 65F6 9010 5E27 94FE 8DEF 4ECD 4FDD 7559 0020 0070 0072 006F 0063 0065 0073 0073 0046 0072 0061 006D 0065 0028 0076 0061 006C 0075 0065 0073 0029 0020 517C 5BB9 65E7 63A5 53E3'
        RawBypass = U '539F 59CB 65C1 8DEF'
        AlgoBypass = U '7B97 6CD5 65C1 8DEF'
        AlgoOut = U '7B97 6CD5 8F93 51FA'
    }

    Rect 0.00 0.00 $pageW $pageH '' $C.White 'none' 9.0 $false 0.0 0.0 | Out-Null

    Rect 2.05 0.34 7.50 0.56 $L.Title $C.RedSoft $C.Red 12.5 $true 0.9 0.03 | Out-Null
    Rect 0.60 1.04 4.15 0.40 $L.Anchor $C.PurpleSoft $C.Purple 8.6 $true 0.8 0.02 | Out-Null
    Rect 6.85 1.04 4.15 0.40 $L.Reuse $C.PurpleSoft $C.Purple 8.4 $true 0.8 0.02 | Out-Null

    Rect 0.60 1.62 2.30 0.58 $L.Live $C.GreenSoft $C.Green 9.4 $true 0.85 0.03 | Out-Null
    Rect 4.00 1.62 3.60 0.58 $L.Window $C.TealSoft $C.Teal 9.4 $true 0.85 0.03 | Out-Null
    Rect 8.70 1.62 2.30 0.58 $L.Imported $C.GreenSoft $C.Green 9.4 $true 0.85 0.03 | Out-Null

    Rect 3.15 2.42 5.35 4.10 '' $C.OrangeSoft $C.Orange 9.0 $false 0.9 0.05 | Out-Null
    Rect 3.45 2.62 4.75 0.42 $L.Algo 'RGB(255,251,244)' $C.Orange 10.8 $true 0.8 0.02 | Out-Null

    $stackX = 4.02
    $stackW = 3.56
    $boxH = 0.34
    $steps = @(
        @{ y = 3.16; t = $L.Step1 },
        @{ y = 3.60; t = $L.Step2 },
        @{ y = 4.04; t = $L.Step3 },
        @{ y = 4.48; t = $L.Step4 },
        @{ y = 4.92; t = $L.Step5 },
        @{ y = 5.36; t = $L.Step6 },
        @{ y = 5.80; t = $L.Step7 },
        @{ y = 6.24; t = $L.Step8 }
    )

    foreach ($s in $steps) {
        Rect $stackX $s.y $stackW $boxH $s.t $C.BlueSoft $C.Blue 8.6 $true 0.78 0.02 | Out-Null
    }

    Rect 8.78 4.00 2.22 0.78 $L.Fallback $C.PurpleSoft $C.Purple 8.6 $true 0.8 0.03 | Out-Null
    Rect 4.02 6.92 3.56 0.56 $L.Output 'RGB(255,250,242)' $C.Orange 9.0 $true 0.82 0.03 | Out-Null

    Rect 0.60 7.68 2.60 0.58 $L.Plot1 $C.GreenSoft $C.Green 9.2 $true 0.82 0.03 | Out-Null
    Rect 4.02 7.68 3.02 0.58 $L.Plot2 $C.TealSoft $C.Teal 9.2 $true 0.82 0.03 | Out-Null
    Rect 7.98 7.68 3.02 0.58 $L.Plot3 $C.TealSoft $C.Teal 9.2 $true 0.82 0.03 | Out-Null

    Label 0.68 7.28 1.40 0.18 $L.RawBypass 7.8 | Out-Null
    Label 8.74 3.76 1.26 0.18 $L.AlgoBypass 7.8 | Out-Null
    Label 5.00 6.70 1.10 0.18 $L.AlgoOut 7.8 | Out-Null
    Label 1.45 8.42 8.70 0.20 $L.Note 7.8 | Out-Null

    Arrow 2.90 1.91 4.00 1.91 $C.Green 0.78
    Arrow 8.70 1.91 7.60 1.91 $C.Green 0.78
    Arrow 5.80 2.20 5.80 3.16 $C.Teal 0.82

    for ($i = 0; $i -lt ($steps.Count - 1); $i++) {
        $cx = $stackX + ($stackW / 2.0)
        $y1 = $steps[$i].y + $boxH
        $y2 = $steps[$i + 1].y
        Arrow $cx $y1 $cx $y2 $C.Blue 0.76
    }

    $busX = 3.32
    BusH 3.20 $busX 1.91 $C.Green 0.76
    BusV $busX 1.91 7.97 $C.Green 0.76
    Arrow $busX 7.97 1.90 7.97 $C.Green 0.76
    Arrow 1.90 7.97 1.90 7.68 $C.Green 0.76

    BusH 7.58 8.38 4.21 $C.Purple 0.76
    BusV 8.38 3.77 4.39 $C.Purple 0.76
    BusV 7.58 4.21 4.21 $C.Purple 0.76
    BusH 7.58 7.58 3.77 $C.Purple 0.76
    Arrow 8.38 4.39 8.78 4.39 $C.Purple 0.76

    $outX = $stackX + ($stackW / 2.0)
    Arrow $outX 6.58 $outX 6.92 $C.Orange 0.80
    Arrow 5.80 7.48 5.80 7.68 $C.Teal 0.78
    Arrow 9.49 7.48 9.49 7.68 $C.Teal 0.78
    BusH 5.80 9.49 7.48 $C.Teal 0.76
    BusV 5.80 7.20 7.48 $C.Teal 0.76
    BusV 9.49 7.20 7.48 $C.Teal 0.76
}

$dir = Split-Path -Parent $VsdxPath
if (-not (Test-Path $dir)) {
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
}

$backup = $null
if (Test-Path $VsdxPath) {
    $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
    $base = [System.IO.Path]::GetFileNameWithoutExtension($VsdxPath)
    $backup = Join-Path $dir ("{0}.backup-{1}.vsdx" -f $base, $stamp)
    Copy-Item -LiteralPath $VsdxPath -Destination $backup
}

$visio = New-Object -ComObject Visio.Application
$visio.Visible = $false
$visio.AlertResponse = 7

try {
    if (Test-Path $VsdxPath) {
        $doc = $visio.Documents.Open($VsdxPath)
    } else {
        $doc = $visio.Documents.Add('')
        $doc.SaveAs($VsdxPath)
    }

    $script:Page = $doc.Pages.Item(1)
    $script:Page.PageSheet.CellsU('PageWidth').FormulaU = "$pageW in"
    $script:Page.PageSheet.CellsU('PageHeight').FormulaU = "$pageH in"

    while ($script:Page.Shapes.Count -gt 0) {
        $script:Page.Shapes.Item(1).Delete()
    }

    Draw-Diagram

    $doc.Save()
    if ($PreviewPath) {
        $script:Page.Export($PreviewPath)
    }

    if ($backup) {
        Write-Output "Backup: $backup"
    } else {
        Write-Output 'Backup: not applicable (new file)'
    }
    Write-Output "Saved: $VsdxPath"
    if ($PreviewPath) {
        Write-Output "Preview: $PreviewPath"
    }

    $doc.Close()
} finally {
    $visio.Quit()
}
