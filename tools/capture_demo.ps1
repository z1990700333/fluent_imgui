param(
    [string]$ExePath = ".\build\Release\fluent_imgui_demo_dx11.exe",
    [string]$OutDir = ".\visual_captures",
    [int[]]$Pages = @(0, 1, 2, 3, 4, 5, 7, 8)
)

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class CaptureWin32 {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left; public int Top; public int Right; public int Bottom; }
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT rect);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr hWnd, IntPtr hWndInsertAfter, int X, int Y, int cx, int cy, uint uFlags);
}
"@

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

for ($i = 0; $i -lt $Pages.Count; $i++) {
    $page = $Pages[$i]
    $name = "{0:d2}.png" -f ($i + 1)
    $p = Start-Process -FilePath $ExePath -ArgumentList "--page=$page" -PassThru
    try {
        Start-Sleep -Milliseconds 900
        $p.Refresh()
        $hwnd = $p.MainWindowHandle
        if ($hwnd -eq [IntPtr]::Zero) {
            Start-Sleep -Milliseconds 600
            $p.Refresh()
            $hwnd = $p.MainWindowHandle
        }
        if ($hwnd -eq [IntPtr]::Zero) {
            throw "Window handle not found for page $page"
        }
        $HWND_TOPMOST = [IntPtr]::new(-1)
        $SWP_NOMOVE = 0x0002
        $SWP_NOSIZE = 0x0001
        [CaptureWin32]::SetWindowPos($hwnd, $HWND_TOPMOST, 0, 0, 0, 0, $SWP_NOMOVE -bor $SWP_NOSIZE) | Out-Null
        [CaptureWin32]::SetForegroundWindow($hwnd) | Out-Null
        Start-Sleep -Milliseconds 250

        $rect = New-Object CaptureWin32+RECT
        [CaptureWin32]::GetWindowRect($hwnd, [ref]$rect) | Out-Null
        $w = $rect.Right - $rect.Left
        $h = $rect.Bottom - $rect.Top
        if ($w -ne 1280 -or $h -ne 720) {
            Write-Warning "Page $page captured size is ${w}x${h}, expected 1280x720"
        }

        $bmp = New-Object System.Drawing.Bitmap $w, $h
        $graphics = [System.Drawing.Graphics]::FromImage($bmp)
        $graphics.CopyFromScreen($rect.Left, $rect.Top, 0, 0, $bmp.Size)
        $out = Join-Path $OutDir $name
        $bmp.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
        $graphics.Dispose()
        $bmp.Dispose()
        Write-Host "Captured page $page -> $out"
    } finally {
        if ($p -and -not $p.HasExited) {
            $p.CloseMainWindow() | Out-Null
            Start-Sleep -Milliseconds 300
            if (-not $p.HasExited) {
                Stop-Process -Id $p.Id -Force
            }
        }
    }
}
