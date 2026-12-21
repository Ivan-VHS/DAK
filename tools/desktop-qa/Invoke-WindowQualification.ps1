[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$FilePath,

    [string[]]$ArgumentList = @(),

    [string]$WorkingDirectory = (Get-Location).Path,

    [string]$ExpectedRootArgument = "",

    [string]$WindowTitlePattern = ".+",

    [ValidateRange(5, 120)]
    [int]$StartupSeconds = 25,

    [ValidateRange(1, 30)]
    [int]$CloseSeconds = 8,

    [switch]$RequireMultipleMonitors,

    [switch]$RequireMixedDpi,

    [switch]$AllowNonPerMonitorV2
)

$ErrorActionPreference = "Stop"

function Get-DescendantProcessIds {
    param([Parameter(Mandatory = $true)][int]$RootProcessId)

    # PyInstaller one-file applications create a child process for the GUI.
    # Include descendants so the probe attaches to the process that owns HWND.
    $records = @(Get-CimInstance -ClassName Win32_Process -ErrorAction SilentlyContinue)
    $ids = [System.Collections.Generic.HashSet[int]]::new()
    [void]$ids.Add($RootProcessId)

    $changed = $true
    while ($changed) {
        $changed = $false
        foreach ($record in $records) {
            $childId = [int]$record.ProcessId
            $parentId = [int]$record.ParentProcessId
            if (-not $ids.Contains($childId) -and $ids.Contains($parentId)) {
                [void]$ids.Add($childId)
                $changed = $true
            }
        }
    }
    return $ids
}

$nativeSource = @"
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;

public static class DakWindowProbe
{
    [StructLayout(LayoutKind.Sequential)]
    public struct Rect { public int Left, Top, Right, Bottom; }

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Auto)]
    private struct MonitorInfoEx
    {
        public uint Size;
        public Rect Monitor;
        public Rect Work;
        public uint Flags;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)]
        public string Device;
    }

    public sealed class MonitorSnapshot
    {
        public IntPtr Handle { get; set; }
        public string Device { get; set; }
        public int Left { get; set; }
        public int Top { get; set; }
        public int Right { get; set; }
        public int Bottom { get; set; }
        public int Width { get { return Right - Left; } }
        public int Height { get { return Bottom - Top; } }
    }

    public sealed class WindowSnapshot
    {
        public string Title { get; set; }
        public int Left { get; set; }
        public int Top { get; set; }
        public int Right { get; set; }
        public int Bottom { get; set; }
        public int Width { get { return Right - Left; } }
        public int Height { get { return Bottom - Top; } }
        public uint Dpi { get; set; }
        public int DpiAwareness { get; set; }
        public bool PerMonitorV2 { get; set; }
        public IntPtr Monitor { get; set; }
    }

    private delegate bool EnumWindowsCallback(IntPtr hwnd, IntPtr data);
    private delegate bool EnumMonitorsCallback(IntPtr monitor, IntPtr hdc, ref Rect rect, IntPtr data);

    [DllImport("user32.dll")]
    private static extern bool EnumWindows(EnumWindowsCallback callback, IntPtr data);

    [DllImport("user32.dll")]
    private static extern bool IsWindowVisible(IntPtr hwnd);

    [DllImport("user32.dll")]
    private static extern IntPtr GetWindow(IntPtr hwnd, uint command);

    [DllImport("user32.dll")]
    private static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint processId);

    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    private static extern int GetWindowText(IntPtr hwnd, StringBuilder text, int maxCount);

    [DllImport("user32.dll")]
    private static extern bool GetWindowRect(IntPtr hwnd, out Rect rect);

    [DllImport("user32.dll")]
    private static extern uint GetDpiForWindow(IntPtr hwnd);

    [DllImport("user32.dll")]
    private static extern IntPtr GetWindowDpiAwarenessContext(IntPtr hwnd);

    [DllImport("user32.dll")]
    private static extern int GetAwarenessFromDpiAwarenessContext(IntPtr value);

    [DllImport("user32.dll")]
    private static extern bool AreDpiAwarenessContextsEqual(IntPtr first, IntPtr second);

    [DllImport("user32.dll")]
    private static extern IntPtr MonitorFromWindow(IntPtr hwnd, uint flags);

    [DllImport("user32.dll", CharSet = CharSet.Auto)]
    private static extern bool GetMonitorInfo(IntPtr monitor, ref MonitorInfoEx info);

    [DllImport("user32.dll")]
    private static extern bool EnumDisplayMonitors(IntPtr hdc, IntPtr clip, EnumMonitorsCallback callback, IntPtr data);

    [DllImport("user32.dll")]
    private static extern bool ShowWindow(IntPtr hwnd, int command);

    [DllImport("user32.dll", SetLastError = true)]
    private static extern bool SetWindowPos(IntPtr hwnd, IntPtr insertAfter, int x, int y, int width, int height, uint flags);

    [DllImport("user32.dll", SetLastError = true)]
    private static extern IntPtr SendMessageTimeout(IntPtr hwnd, uint message, UIntPtr wParam, IntPtr lParam, uint flags, uint timeout, out UIntPtr result);

    [DllImport("user32.dll", SetLastError = true)]
    private static extern bool PostMessage(IntPtr hwnd, uint message, IntPtr wParam, IntPtr lParam);

    public static IntPtr[] GetVisibleTopLevelWindows(int processId)
    {
        var result = new List<IntPtr>();
        EnumWindows(delegate(IntPtr hwnd, IntPtr data)
        {
            uint ownerPid;
            GetWindowThreadProcessId(hwnd, out ownerPid);
            if (ownerPid == (uint)processId && IsWindowVisible(hwnd) && GetWindow(hwnd, 4) == IntPtr.Zero)
                result.Add(hwnd);
            return true;
        }, IntPtr.Zero);
        return result.ToArray();
    }

    public static string GetTitle(IntPtr hwnd)
    {
        var text = new StringBuilder(1024);
        GetWindowText(hwnd, text, text.Capacity);
        return text.ToString();
    }

    public static WindowSnapshot InspectWindow(IntPtr hwnd)
    {
        Rect rect;
        if (!GetWindowRect(hwnd, out rect)) throw new InvalidOperationException("GetWindowRect failed.");
        IntPtr context = GetWindowDpiAwarenessContext(hwnd);
        return new WindowSnapshot {
            Title = GetTitle(hwnd),
            Left = rect.Left, Top = rect.Top, Right = rect.Right, Bottom = rect.Bottom,
            Dpi = GetDpiForWindow(hwnd),
            DpiAwareness = GetAwarenessFromDpiAwarenessContext(context),
            PerMonitorV2 = AreDpiAwarenessContextsEqual(context, new IntPtr(-4)),
            Monitor = MonitorFromWindow(hwnd, 2)
        };
    }

    public static MonitorSnapshot[] GetMonitors()
    {
        var result = new List<MonitorSnapshot>();
        EnumMonitorsCallback callback = delegate(IntPtr monitor, IntPtr hdc, ref Rect rect, IntPtr data)
        {
            var info = new MonitorInfoEx();
            info.Size = (uint)Marshal.SizeOf(typeof(MonitorInfoEx));
            if (GetMonitorInfo(monitor, ref info)) {
                result.Add(new MonitorSnapshot {
                    Handle = monitor, Device = info.Device ?? "",
                    Left = info.Monitor.Left, Top = info.Monitor.Top,
                    Right = info.Monitor.Right, Bottom = info.Monitor.Bottom
                });
            }
            return true;
        };
        EnumDisplayMonitors(IntPtr.Zero, IntPtr.Zero, callback, IntPtr.Zero);
        return result.ToArray();
    }

    public static bool MoveToMonitor(IntPtr hwnd, MonitorSnapshot monitor)
    {
        ShowWindow(hwnd, 9); // SW_RESTORE
        var snapshot = InspectWindow(hwnd);
        int width = Math.Min(Math.Max(snapshot.Width, 420), Math.Max(420, monitor.Width - 48));
        int height = Math.Min(Math.Max(snapshot.Height, 280), Math.Max(280, monitor.Height - 72));
        int x = monitor.Left + Math.Max(16, (monitor.Width - width) / 2);
        int y = monitor.Top + Math.Max(16, (monitor.Height - height) / 2);
        return SetWindowPos(hwnd, IntPtr.Zero, x, y, width, height, 0x0014); // NOZORDER | NOACTIVATE
    }

    public static bool IsResponsive(IntPtr hwnd)
    {
        UIntPtr result;
        return SendMessageTimeout(hwnd, 0x0000, UIntPtr.Zero, IntPtr.Zero, 0x0002, 1500, out result) != IntPtr.Zero;
    }

    public static void CloseWindow(IntPtr hwnd)
    {
        PostMessage(hwnd, 0x0010, IntPtr.Zero, IntPtr.Zero); // WM_CLOSE
    }
}
"@

Add-Type -TypeDefinition $nativeSource -Language CSharp

$resolvedFile = (Resolve-Path -LiteralPath $FilePath).Path
$resolvedWorkingDirectory = (Resolve-Path -LiteralPath $WorkingDirectory).Path

if (-not [string]::IsNullOrEmpty($ExpectedRootArgument)) {
    if ($ExpectedRootArgument -ne $resolvedWorkingDirectory) {
        throw "ExpectedRootArgument must match the resolved WorkingDirectory."
    }
    if ($ArgumentList.Count -ne 2 -or
        $ArgumentList[0] -cne "--root" -or
        $ArgumentList[1] -ne $ExpectedRootArgument) {
        throw "Expected ArgumentList to contain exactly two entries: '--root' and the expected root path."
    }
}
$process = $null
$window = [IntPtr]::Zero
$windowProcessId = 0
$launchedProcessIds = [System.Collections.Generic.HashSet[int]]::new()
$report = [ordered]@{
    application = $resolvedFile
    argumentListCount = $ArgumentList.Count
    rootArgumentVerified = (-not [string]::IsNullOrEmpty($ExpectedRootArgument))
    status = "FAIL"
    windowFound = $false
    windowProcessId = $null
    title = $null
    dpi = $null
    dpiAwareness = $null
    perMonitorV2 = $false
    initialBounds = $null
    monitors = @()
    monitorMoveChecks = @()
    multiMonitor = "NOT_RUN"
    mixedDpi = "NOT_RUN"
    responsive = $false
}

try {
    $start = @{
        FilePath = $resolvedFile
        WorkingDirectory = $resolvedWorkingDirectory
        PassThru = $true
        ErrorAction = "Stop"
    }
    if ($ArgumentList.Count -gt 0) { $start.ArgumentList = $ArgumentList }
    $process = Start-Process @start
    [void]$launchedProcessIds.Add([int]$process.Id)

    $deadline = (Get-Date).AddSeconds($StartupSeconds)
    while ((Get-Date) -lt $deadline) {
        $process.Refresh()
        if ($process.HasExited) {
            throw "Application exited before creating a visible window (exit code $($process.ExitCode))."
        }
        $candidateProcessIds = @(Get-DescendantProcessIds -RootProcessId $process.Id)
        foreach ($candidatePid in $candidateProcessIds) {
            [void]$launchedProcessIds.Add([int]$candidatePid)
            foreach ($handle in [DakWindowProbe]::GetVisibleTopLevelWindows([int]$candidatePid)) {
                $title = [DakWindowProbe]::GetTitle($handle)
                if ($title -match $WindowTitlePattern) {
                    $window = $handle
                    $windowProcessId = [int]$candidatePid
                    break
                }
            }
            if ($window -ne [IntPtr]::Zero) { break }
        }
        if ($window -ne [IntPtr]::Zero) { break }
        Start-Sleep -Milliseconds 200
    }

    if ($window -eq [IntPtr]::Zero) {
        throw "No visible top-level window owned by PID $($process.Id) appeared within $StartupSeconds seconds."
    }

    $snapshot = [DakWindowProbe]::InspectWindow($window)
    if ($snapshot.Width -lt 320 -or $snapshot.Height -lt 200) {
        throw "Window is too small for a usable desktop surface: $($snapshot.Width)x$($snapshot.Height)."
    }
    if ($snapshot.Dpi -lt 48 -or $snapshot.Dpi -gt 768) {
        throw "GetDpiForWindow returned an implausible value: $($snapshot.Dpi)."
    }
    if (-not $AllowNonPerMonitorV2 -and -not $snapshot.PerMonitorV2) {
        throw "The real application window is not Per-Monitor-V2 DPI aware (awareness=$($snapshot.DpiAwareness), dpi=$($snapshot.Dpi))."
    }
    if (-not [DakWindowProbe]::IsResponsive($window)) {
        throw "The main window did not answer WM_NULL within 1500 ms."
    }

    $monitors = @([DakWindowProbe]::GetMonitors())
    if ($monitors.Count -lt 1) { throw "Windows did not report any display monitors." }
    if ($RequireMultipleMonitors -and $monitors.Count -lt 2) {
        throw "At least two active monitors are required, but Windows reports $($monitors.Count)."
    }

    $report.windowFound = $true
    $report.windowProcessId = $windowProcessId
    $report.title = $snapshot.Title
    $report.dpi = $snapshot.Dpi
    $report.dpiAwareness = $snapshot.DpiAwareness
    $report.perMonitorV2 = $snapshot.PerMonitorV2
    $report.initialBounds = [ordered]@{
        left = $snapshot.Left; top = $snapshot.Top; right = $snapshot.Right; bottom = $snapshot.Bottom
        width = $snapshot.Width; height = $snapshot.Height
    }
    $report.monitors = @($monitors | ForEach-Object {
        [ordered]@{ device = $_.Device; left = $_.Left; top = $_.Top; right = $_.Right; bottom = $_.Bottom; width = $_.Width; height = $_.Height }
    })

    if ($monitors.Count -ge 2) {
        $observedDpi = @()
        foreach ($monitor in $monitors) {
            if (-not [DakWindowProbe]::MoveToMonitor($window, $monitor)) {
                throw "Could not move the application window to display $($monitor.Device)."
            }
            $moveDeadline = (Get-Date).AddSeconds(3)
            $moved = $false
            do {
                Start-Sleep -Milliseconds 150
                $afterMove = [DakWindowProbe]::InspectWindow($window)
                if ($afterMove.Monitor -eq $monitor.Handle) { $moved = $true; break }
            } while ((Get-Date) -lt $moveDeadline)

            if (-not $moved) {
                throw "The application window did not transition to display $($monitor.Device)."
            }
            if ($afterMove.Dpi -lt 48 -or $afterMove.Dpi -gt 768) {
                throw "DPI became invalid after moving to display $($monitor.Device)."
            }
            if (-not $AllowNonPerMonitorV2 -and -not $afterMove.PerMonitorV2) {
                throw "Per-Monitor-V2 awareness was lost after moving to display $($monitor.Device)."
            }
            $observedDpi += [int]$afterMove.Dpi
            $report.monitorMoveChecks += [ordered]@{
                device = $monitor.Device
                dpi = $afterMove.Dpi
                width = $afterMove.Width
                height = $afterMove.Height
                passed = $true
            }
        }
        $report.multiMonitor = "PASS"
        $distinctDpi = @($observedDpi | Sort-Object -Unique)
        if ($distinctDpi.Count -ge 2) {
            $report.mixedDpi = "PASS"
        } else {
            $report.mixedDpi = "SKIP: all active displays reported the same effective window DPI"
            if ($RequireMixedDpi) {
                throw "Mixed-DPI qualification requires at least two distinct GetDpiForWindow values; observed: $($distinctDpi -join ', ')."
            }
        }
    } else {
        $report.multiMonitor = "SKIP: only one active monitor is attached to this runner"
        $report.mixedDpi = "SKIP: fewer than two active monitors"
        if ($RequireMixedDpi) {
            throw "Mixed-DPI qualification requires at least two active monitors."
        }
    }

    $report.responsive = [DakWindowProbe]::IsResponsive($window)
    if (-not $report.responsive) { throw "The main window stopped responding during the monitor checks." }
    $report.status = "PASS"
}
catch {
    $report.error = $_.Exception.Message
}
finally {
    if ($window -ne [IntPtr]::Zero) {
        [DakWindowProbe]::CloseWindow($window)
    }
    if ($process -ne $null) {
        try {
            if (-not $process.WaitForExit($CloseSeconds * 1000)) {
                foreach ($processId in @($launchedProcessIds)) {
                    Stop-Process -Id ([int]$processId) -Force -ErrorAction SilentlyContinue
                }
                $report.forcedClose = $true
                $process.Refresh()
            }
            $report.exitCode = if ($process.HasExited) { $process.ExitCode } else { $null }
        } catch { }
    }
}

$report.cleanShutdown = ($report.exitCode -eq 0 -and $report.forcedClose -ne $true)
if ($report.status -eq "PASS" -and -not $report.cleanShutdown) {
    $report.status = "FAIL"
    if (-not $report.error) {
        $report.error = "The application did not exit cleanly after WM_CLOSE (exit code: $($report.exitCode); forcedClose: $($report.forcedClose -eq $true))."
    }
}

$report | ConvertTo-Json -Depth 6 | Write-Output
if ($report.status -ne "PASS") { exit 1 }
