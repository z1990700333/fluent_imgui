param(
    [string]$ExePath = ".\build\Release\fluent_imgui_demo_dx11.exe",
    [string]$OutDir = ".\visual_interactions"
)

$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class InteractionSmokeWin32 {
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left; public int Top; public int Right; public int Bottom; }
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT rect);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr hWnd, IntPtr hWndInsertAfter, int X, int Y, int cx, int cy, uint uFlags);
  [DllImport("user32.dll")] public static extern bool SetCursorPos(int X, int Y);
  [DllImport("user32.dll")] public static extern void mouse_event(uint dwFlags, uint dx, uint dy, uint dwData, UIntPtr dwExtraInfo);
}
"@

function Save-Capture($hwnd, $name) {
    $rect = New-Object InteractionSmokeWin32+RECT
    [InteractionSmokeWin32]::GetWindowRect($hwnd, [ref]$rect) | Out-Null
    $w = $rect.Right - $rect.Left
    $h = $rect.Bottom - $rect.Top
    $bmp = New-Object System.Drawing.Bitmap $w, $h
    $graphics = [System.Drawing.Graphics]::FromImage($bmp)
    $graphics.CopyFromScreen($rect.Left, $rect.Top, 0, 0, $bmp.Size)
    $bmp.Save((Join-Path $OutDir $name), [System.Drawing.Imaging.ImageFormat]::Png)
    $graphics.Dispose()
    $bmp.Dispose()
}

function Click-At($x, $y) {
    [InteractionSmokeWin32]::SetCursorPos($x, $y) | Out-Null
    Start-Sleep -Milliseconds 160
    [InteractionSmokeWin32]::mouse_event(0x0002, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 80
    [InteractionSmokeWin32]::mouse_event(0x0004, 0, 0, 0, [UIntPtr]::Zero)
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$p = Start-Process -FilePath $ExePath -ArgumentList "--page=2" -PassThru
try {
    Start-Sleep -Milliseconds 900
    $p.Refresh()
    $hwnd = $p.MainWindowHandle
    if ($hwnd -eq [IntPtr]::Zero) {
        throw "Window handle not found"
    }
    $HWND_TOPMOST = [IntPtr]::new(-1)
    $SWP_NOMOVE = 0x0002
    $SWP_NOSIZE = 0x0001
    [InteractionSmokeWin32]::SetWindowPos($hwnd, $HWND_TOPMOST, 0, 0, 0, 0, $SWP_NOMOVE -bor $SWP_NOSIZE) | Out-Null
    [InteractionSmokeWin32]::SetForegroundWindow($hwnd) | Out-Null
    Start-Sleep -Milliseconds 250
    $rect = New-Object InteractionSmokeWin32+RECT
    [InteractionSmokeWin32]::GetWindowRect($hwnd, [ref]$rect) | Out-Null

    [InteractionSmokeWin32]::SetCursorPos($rect.Left + 374, $rect.Top + 130) | Out-Null
    Start-Sleep -Milliseconds 240
    Save-Capture $hwnd "01_button_hover.png"

    Click-At ($rect.Left + 315) ($rect.Top + 522)
    Start-Sleep -Milliseconds 220
    Save-Capture $hwnd "02_toast_enter.png"

    Click-At ($rect.Left + 62) ($rect.Top + 188)
    Start-Sleep -Milliseconds 260
    Click-At ($rect.Left + 724) ($rect.Top + 264)
    Start-Sleep -Milliseconds 220
    Save-Capture $hwnd "03_toggle.png"

    Click-At ($rect.Left + 61) ($rect.Top + 438)
    Start-Sleep -Milliseconds 260
    Click-At ($rect.Left + 327) ($rect.Top + 204)
    Start-Sleep -Milliseconds 220
    Save-Capture $hwnd "04_dialog.png"
} finally {
    if ($p -and -not $p.HasExited) {
        $p.CloseMainWindow() | Out-Null
        Start-Sleep -Milliseconds 300
        if (-not $p.HasExited) {
            Stop-Process -Id $p.Id -Force
        }
    }
}
