# Development helper: run the packaged EBOOT.PBP in PPSSPP and capture the
# emulator window so the rendered PSP output can be inspected.
#
#   powershell -ExecutionPolicy Bypass -File tools/ppsspp-shot.ps1 -Out shot.png
#   ... -Keys CROSS,DOWN,"RIGHT:600"   press PSP buttons before capturing
#       (button names below; "NAME:ms" holds it for that many milliseconds)
#
# The capture is aborted unless PPSSPP is verifiably the foreground window, so
# it can never grab unrelated windows.
param(
    [int]$BootSeconds = 10,
    [int]$AfterSeconds = 1,
    [int]$GapMs = 120,
    [string]$Out = "$env:TEMP\ppsspp_shot.png",
    [string]$Ppsspp = "C:\Program Files\PPSSPP\PPSSPPWindows64.exe",
    [string[]]$Keys = @(),
    [string]$Eboot = "",
    [switch]$ResetSaves,
    [switch]$KeepOpen
)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing

Add-Type @"
using System;
using System.Runtime.InteropServices;
public struct RECT { public int Left, Top, Right, Bottom; }
public class W32 {
    [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref System.Drawing.Point p);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern int GetWindowThreadProcessId(IntPtr h, out int pid);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern bool BringWindowToTop(IntPtr h);
    [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
    [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint a, uint b, bool attach);
    [DllImport("kernel32.dll")] public static extern uint GetCurrentThreadId();
    [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint mapType);
    [DllImport("user32.dll")] static extern uint SendInput(uint n, INPUT[] inputs, int size);

    [StructLayout(LayoutKind.Sequential)]
    struct KEYBDINPUT { public ushort wVk, wScan; public uint dwFlags, time; public IntPtr extra; }
    // sizeof(INPUT) is 40 on x64: the union is sized by MOUSEINPUT, not
    // KEYBDINPUT. Getting this wrong makes SendInput fail with ERROR_INVALID_PARAMETER.
    [StructLayout(LayoutKind.Explicit, Size = 40)]
    struct INPUT {
        [FieldOffset(0)] public uint type;
        [FieldOffset(8)] public KEYBDINPUT ki;
    }

    // Injects a real scancode key press/release. PPSSPP reads keyboard state
    // through raw input, which ignores higher level helpers like SendKeys.
    public static void TapKey(ushort vk, bool extended, int holdMs) {
        ushort scan = (ushort)MapVirtualKey(vk, 0);
        uint flags = 0x0008;                       // KEYEVENTF_SCANCODE
        if (extended) flags |= 0x0001;             // KEYEVENTF_EXTENDEDKEY

        INPUT[] down = new INPUT[1];
        down[0].type = 1;                          // INPUT_KEYBOARD
        down[0].ki.wVk = 0;
        down[0].ki.wScan = scan;
        down[0].ki.dwFlags = flags;
        SendInput(1, down, Marshal.SizeOf(typeof(INPUT)));

        System.Threading.Thread.Sleep(holdMs);

        INPUT[] up = new INPUT[1];
        up[0].type = 1;
        up[0].ki.wVk = 0;
        up[0].ki.wScan = scan;
        up[0].ki.dwFlags = flags | 0x0002;         // KEYEVENTF_KEYUP
        SendInput(1, up, Marshal.SizeOf(typeof(INPUT)));
    }

    // SetForegroundWindow is ignored for background callers unless the caller
    // shares an input queue with the current foreground thread.
    public static void ForceForeground(IntPtr h) {
        int dummy;
        uint fgThread = (uint)GetWindowThreadProcessId(GetForegroundWindow(), out dummy);
        uint myThread = GetCurrentThreadId();
        if (fgThread != myThread) AttachThreadInput(myThread, fgThread, true);
        ShowWindow(h, 9);      // SW_RESTORE
        BringWindowToTop(h);
        SetForegroundWindow(h);
        if (fgThread != myThread) AttachThreadInput(myThread, fgThread, false);
    }
}
"@ -ReferencedAssemblies System.Drawing -ErrorAction SilentlyContinue

$eboot = (Resolve-Path (Join-Path $PSScriptRoot "..\EBOOT.PBP")).Path
if ($Eboot) { $eboot = (Resolve-Path $Eboot).Path }

if ($ResetSaves) {
    # Save files live beside the EBOOT; clearing them makes runs deterministic.
    Get-ChildItem (Split-Path $eboot) -Filter "snake_*.dat" -ErrorAction SilentlyContinue |
        Remove-Item -Force
}

Get-Process PPSSPPWindows64 -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep -Milliseconds 600

$proc = Start-Process -FilePath $Ppsspp -ArgumentList "`"$eboot`"" -PassThru
Start-Sleep -Seconds $BootSeconds
$proc.Refresh()
if ($proc.HasExited) { Write-Output "FAIL: PPSSPP exited early (code $($proc.ExitCode))"; exit 1 }
Write-Output "Window title: $($proc.MainWindowTitle)"

$shell = New-Object -ComObject WScript.Shell

# Other windows can steal focus at any moment, so confirm PPSSPP really owns
# the foreground before sending input or capturing.
function Test-PpssppFocus {
    param($Process)
    $owner = 0
    [void][W32]::GetWindowThreadProcessId([W32]::GetForegroundWindow(), [ref]$owner)
    return $owner -eq $Process.Id
}

function Assert-PpssppFocus {
    param($Process)
    if (Test-PpssppFocus $Process) { return $true }
    for ($attempt = 0; $attempt -lt 30; $attempt++) {
        $Process.Refresh()
        # The emulator can quit mid-sequence (e.g. the game reached EXIT), which
        # leaves MainWindowHandle empty; bail out instead of throwing.
        if ($Process.HasExited) { return $false }
        $handle = $Process.MainWindowHandle
        if (-not $handle -or $handle -eq [IntPtr]::Zero) { Start-Sleep -Milliseconds 200; continue }
        [W32]::ForceForeground($handle)
        $null = $shell.AppActivate($Process.Id)
        Start-Sleep -Milliseconds 350
        $owner = 0
        [void][W32]::GetWindowThreadProcessId([W32]::GetForegroundWindow(), [ref]$owner)
        if ($owner -eq $Process.Id) { return $true }
    }
    return $false
}

if (-not (Assert-PpssppFocus $proc)) {
    if (-not $KeepOpen) { Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue }
    Write-Output "FAIL: could not give PPSSPP focus."
    exit 1
}
Start-Sleep -Milliseconds 500

# PSP button names mapped to the PPSSPP default keyboard bindings.
# Value is @(virtual-key, is-extended-key).
$buttonMap = @{
    "CROSS"    = @(0x5A, $false)   # Z
    "CIRCLE"   = @(0x58, $false)   # X
    "SQUARE"   = @(0x41, $false)   # A
    "TRIANGLE" = @(0x53, $false)   # S
    "START"    = @(0x20, $false)   # Space
    "SELECT"   = @(0x56, $false)   # V
    "UP"       = @(0x26, $true)
    "DOWN"     = @(0x28, $true)
    "LEFT"     = @(0x25, $true)
    "RIGHT"    = @(0x27, $true)
    "ESC"      = @(0x1B, $false)   # PPSSPP pause menu, useful for diagnostics
}

# powershell -File passes an array argument as one comma-joined string, so
# split again here to accept both invocation styles.
$keyList = @($Keys | ForEach-Object { $_ -split ',' } | Where-Object { $_ -ne "" })

foreach ($k in $keyList) {
    $name = $k.Trim().ToUpper()
    # "NAME:ms" holds the button down for the given duration.
    $holdMs = 90
    if ($name -match "^(.+):(\d+)$") { $name = $Matches[1]; $holdMs = [int]$Matches[2] }

    # WAIT:ms simply pauses; the snake keeps its current direction, which makes
    # scripted sweeps of the board possible.
    if ($name -eq "WAIT") {
        Start-Sleep -Milliseconds $holdMs
        continue
    }
    if (-not $buttonMap.ContainsKey($name)) {
        Write-Output "WARN: unknown button '$k' (use CROSS/CIRCLE/START/UP/DOWN/LEFT/RIGHT...)"
        continue
    }
    if (-not (Assert-PpssppFocus $proc)) {
        Write-Output "WARN: lost focus before sending '$k'"
        break
    }
    $vk, $extended = $buttonMap[$name]
    [W32]::TapKey($vk, $extended, $holdMs)
    Start-Sleep -Milliseconds $GapMs
}
if ($AfterSeconds -gt 0) { Start-Sleep -Seconds $AfterSeconds }

$null = Assert-PpssppFocus $proc
Start-Sleep -Milliseconds 400

# Capture the foreground window, but only if it belongs to the PPSSPP process.
# PPSSPP owns several windows, so compare owning process rather than handle.
$fg = [W32]::GetForegroundWindow()
$fgPid = 0
[void][W32]::GetWindowThreadProcessId($fg, [ref]$fgPid)
if ($fgPid -ne $proc.Id) {
    if (-not $KeepOpen) { Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue }
    Write-Output "FAIL: foreground window belongs to PID $fgPid, not PPSSPP ($($proc.Id)); refusing to capture."
    exit 1
}
$h = $fg

# Client area only - excludes title bar and menu, so we get just the PSP output.
$r = New-Object RECT
[void][W32]::GetClientRect($h, [ref]$r)
$origin = New-Object System.Drawing.Point 0, 0
[void][W32]::ClientToScreen($h, [ref]$origin)
$w = $r.Right - $r.Left; $ht = $r.Bottom - $r.Top
if ($w -le 0 -or $ht -le 0) { Write-Output "FAIL: bad client rect"; exit 1 }

$bmp = New-Object System.Drawing.Bitmap $w, $ht
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen($origin.X, $origin.Y, 0, 0, $bmp.Size)
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()

if (-not $KeepOpen) { Stop-Process -Id $proc.Id -Force -ErrorAction SilentlyContinue }
Write-Output "OK: $Out ($w x $ht)"
