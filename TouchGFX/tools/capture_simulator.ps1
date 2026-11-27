# Captures the simulator without touching the user's desktop: no focus change,
# messages go to the simulator window only.
#   shot=name : PrintWindow of the window (needs an unlocked, visible desktop)
#   fb=name   : F3 to the simulator = TouchGFX saves its framebuffer (works with
#               the screen locked); the BMP is converted to <OutDir>/name.png
#   char=x    : WM_CHAR x (page keys 'd' / 'a')     at=ms : wait until ms
param([string]$Exe, [string]$OutDir, [string]$Plan)
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public class W {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
  [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint msg, IntPtr w, IntPtr l);
  public struct RECT { public int L, T, R, B; }
  public struct POINT { public int X, Y; }
}
"@
[W]::SetProcessDPIAware() | Out-Null
$p = Start-Process -FilePath $Exe -WorkingDirectory (Split-Path (Split-Path (Split-Path $Exe))) -PassThru
$sw = [Diagnostics.Stopwatch]::StartNew()
do { Start-Sleep -Milliseconds 50; $p.Refresh() } while ($p.MainWindowHandle -eq [IntPtr]::Zero -and $sw.ElapsedMilliseconds -lt 5000)
$h = $p.MainWindowHandle
$sw.Restart()
function Shot($name) {
  $p.Refresh(); $h = $p.MainWindowHandle   # SDL may recreate its window after start-up
  $cr = New-Object W+RECT; [W]::GetClientRect($h, [ref]$cr) | Out-Null
  $cw = $cr.R - $cr.L; $ch = $cr.B - $cr.T
  $bmp = New-Object System.Drawing.Bitmap $cw, $ch
  $g = [System.Drawing.Graphics]::FromImage($bmp); $dc = $g.GetHdc()
  [W]::PrintWindow($h, $dc, 3) | Out-Null   # 1 = client only, 2 = render full content
  $g.ReleaseHdc($dc); $g.Dispose()
  $bmp.Save((Join-Path $OutDir "$name.png")); $bmp.Dispose()
}
function FrameShot($name) {
  $dir = Join-Path (Split-Path (Split-Path (Split-Path $Exe))) "screenshots"
  $before = @(Get-ChildItem $dir -Filter *.bmp -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })
  $p.Refresh(); $hw = $p.MainWindowHandle
  [W]::PostMessage($hw, 0x0100, [IntPtr]0x72, [IntPtr]0x003D0001) | Out-Null   # WM_KEYDOWN F3
  [W]::PostMessage($hw, 0x0101, [IntPtr]0x72, [IntPtr]0xC03D0001) | Out-Null   # WM_KEYUP F3
  $t = [Diagnostics.Stopwatch]::StartNew()
  do {
    Start-Sleep -Milliseconds 100
    $new = @(Get-ChildItem $dir -Filter *.bmp -ErrorAction SilentlyContinue | Where-Object { $before -notcontains $_.FullName })
  } while ($new.Count -eq 0 -and $t.ElapsedMilliseconds -lt 3000)
  if ($new.Count -eq 0) { Write-Output "no framebuffer shot for $name"; return }
  Start-Sleep -Milliseconds 200
  $img = [System.Drawing.Image]::FromFile($new[0].FullName)
  $img.Save((Join-Path $OutDir "$name.png"), [System.Drawing.Imaging.ImageFormat]::Png); $img.Dispose()
  Remove-Item $new[0].FullName
}
try {
foreach ($step in $Plan.Split(';')) {
  $kv = $step.Split('=')
  if ($kv[0] -eq 'at') { while ($sw.ElapsedMilliseconds -lt [int]$kv[1]) { Start-Sleep -Milliseconds 20 } }
  if ($kv[0] -eq 'shot') { Shot $kv[1] }
  if ($kv[0] -eq 'fb') { FrameShot $kv[1] }
  if ($kv[0] -eq 'char') { $p.Refresh(); [W]::PostMessage($p.MainWindowHandle, 0x0102, [IntPtr][int][char]$kv[1], [IntPtr]::Zero) | Out-Null }  # WM_CHAR to the simulator only
}
} finally { Stop-Process -Id $p.Id -ErrorAction SilentlyContinue }
