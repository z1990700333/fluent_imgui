param(
    [string]$ReferenceDir = ".\visual_refs",
    [string]$CaptureDir = ".\visual_captures",
    [string]$ReportDir = ".\visual_report",
    [int[]]$Pages = @(1, 2, 3, 4, 5, 6, 7, 8)
)

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
New-Item -ItemType Directory -Force -Path $ReportDir | Out-Null

$summary = @()
foreach ($page in $Pages) {
    $name = "{0:d2}.png" -f $page
    $refPath = Join-Path $ReferenceDir $name
    $capPath = Join-Path $CaptureDir $name
    if (!(Test-Path $refPath) -or !(Test-Path $capPath)) {
        Write-Warning "Skipping $name because reference or capture is missing"
        continue
    }

    $ref = [System.Drawing.Bitmap]::FromFile((Resolve-Path $refPath))
    $cap = [System.Drawing.Bitmap]::FromFile((Resolve-Path $capPath))
    $w = [Math]::Min($ref.Width, $cap.Width)
    $h = [Math]::Min($ref.Height, $cap.Height)
    $diff = New-Object System.Drawing.Bitmap $w, $h

    [double]$sum = 0
    [int]$count = 0
    for ($y = 0; $y -lt $h; $y += 2) {
        for ($x = 0; $x -lt $w; $x += 2) {
            # Exclude the volatile FPS value area on the home page.
            if ($page -eq 1 -and $x -ge 310 -and $x -le 380 -and $y -ge 82 -and $y -le 112) {
                continue
            }
            $a = $ref.GetPixel($x, $y)
            $b = $cap.GetPixel($x, $y)
            $d = ([Math]::Abs($a.R - $b.R) + [Math]::Abs($a.G - $b.G) + [Math]::Abs($a.B - $b.B)) / 3.0
            $sum += $d
            $count++
            $level = [Math]::Min(255, [int]($d * 5))
            $diff.SetPixel($x, $y, [System.Drawing.Color]::FromArgb($level, 0, 0))
        }
    }

    $score = if ($count -gt 0) { $sum / $count } else { 0 }
    $diffPath = Join-Path $ReportDir ("diff_$name")
    $diff.Save($diffPath, [System.Drawing.Imaging.ImageFormat]::Png)
    $summary += [PSCustomObject]@{ Page = $name; MeanPixelDelta = [Math]::Round($score, 2); Diff = $diffPath }

    $ref.Dispose()
    $cap.Dispose()
    $diff.Dispose()
}

$summary | Format-Table -AutoSize
$summary | ConvertTo-Json | Set-Content -Path (Join-Path $ReportDir "summary.json") -Encoding UTF8
