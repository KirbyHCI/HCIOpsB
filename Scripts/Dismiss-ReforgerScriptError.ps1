#Requires -Version 5.1
<#
.SYNOPSIS
  Auto-click Abort (or OK) on Arma Reforger / Workbench script-error modal dialogs.

.DESCRIPTION
  Reforger VME / script assert dialogs block headless playtest loops until you click Abort.
  This uses Win32 window enumeration on Arma process HWNDs and sends BM_CLICK to matching buttons.

  Prevention: launch with -VMErrorMode log_only (see Get-HCIPlaytestVmErrorModeArgs).

.EXAMPLE
  .\scripts\Dismiss-ReforgerScriptError.ps1
  .\scripts\Dismiss-ReforgerScriptError.ps1 -Verbose
#>
[CmdletBinding()]
param(
    [string[]]$ProcessNames = @(
        'ArmaReforgerSteam'
        'ArmaReforgerServer'
        'ArmaReforgerWorkbenchSteam'
        'ArmaReforgerWorkbenchSteamDiag'
    ),
    [string[]]$ButtonTexts = @('Abort', '&Abort', 'OK', '&OK'),
    [switch]$AllWindows
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

if (-not ('WinDialog' -as [type])) {
    Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;

public static class WinDialog
{
    public const int BM_CLICK = 0x00F5;
    public const int WM_CLOSE = 0x0010;

    public delegate bool EnumWindowsProc(IntPtr hWnd, IntPtr lParam);

    [DllImport("user32.dll")]
    public static extern bool EnumWindows(EnumWindowsProc lpEnumFunc, IntPtr lParam);

    [DllImport("user32.dll")]
    public static extern bool EnumChildWindows(IntPtr hWndParent, EnumWindowsProc lpEnumFunc, IntPtr lParam);

    [DllImport("user32.dll")]
    public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint lpdwProcessId);

    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    public static extern int GetWindowText(IntPtr hWnd, StringBuilder lpString, int nMaxCount);

    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    public static extern int GetClassName(IntPtr hWnd, StringBuilder lpClassName, int nMaxCount);

    [DllImport("user32.dll")]
    public static extern bool IsWindowVisible(IntPtr hWnd);

    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    public static extern IntPtr SendMessage(IntPtr hWnd, int Msg, IntPtr wParam, IntPtr lParam);

    public static string ReadText(IntPtr hWnd)
    {
        var sb = new StringBuilder(512);
        GetWindowText(hWnd, sb, sb.Capacity);
        return sb.ToString();
    }

    public static string ReadClass(IntPtr hWnd)
    {
        var sb = new StringBuilder(256);
        GetClassName(hWnd, sb, sb.Capacity);
        return sb.ToString();
    }

    public static bool ClickButton(IntPtr button, out string label)
    {
        label = ReadText(button);
        SendMessage(button, BM_CLICK, IntPtr.Zero, IntPtr.Zero);
        return true;
    }

    public static List<IntPtr> FindButtons(IntPtr root, HashSet<string> wanted)
    {
        var hits = new List<IntPtr>();
        EnumChildWindows(root, (child, _) =>
        {
            var cls = ReadClass(child);
            if (cls != "Button")
                return true;
            var text = ReadText(child);
            if (string.IsNullOrWhiteSpace(text))
                return true;
            foreach (var w in wanted)
            {
                if (string.Equals(text, w, StringComparison.OrdinalIgnoreCase))
                {
                    hits.Add(child);
                    break;
                }
            }
            return true;
        }, IntPtr.Zero);
        return hits;
    }
}
'@
}

$wantedButtons = New-Object 'System.Collections.Generic.HashSet[string]' ([StringComparer]::OrdinalIgnoreCase)
foreach ($b in $ButtonTexts) { [void]$wantedButtons.Add($b) }

$targetPids = New-Object 'System.Collections.Generic.HashSet[int]'
foreach ($name in $ProcessNames) {
    Get-Process -Name $name -ErrorAction SilentlyContinue | ForEach-Object {
        [void]$targetPids.Add($_.Id)
    }
}

if ($targetPids.Count -eq 0) {
    Write-Verbose 'No Arma processes running.'
    return 0
}

$titleNeedles = @('script', 'error', 'virtual machine', 'exception', 'assert', 'abort', 'arma reforger')
$dismissed = 0
$seen = New-Object 'System.Collections.Generic.HashSet[string]'

[WinDialog]::EnumWindows({
    param($hWnd, $lParam)

    if (-not [WinDialog]::IsWindowVisible($hWnd)) { return $true }

    [uint32]$procId = 0
    [void][WinDialog]::GetWindowThreadProcessId($hWnd, [ref]$procId)
    if (-not $targetPids.Contains([int]$procId)) { return $true }

    $title = [WinDialog]::ReadText($hWnd)
    $class = [WinDialog]::ReadClass($hWnd)
    $titleLower = if ($title) { $title.ToLowerInvariant() } else { '' }

    $looksLikeError = $AllWindows.IsPresent
    if (-not $looksLikeError) {
        foreach ($needle in $titleNeedles) {
            if ($titleLower.Contains($needle)) { $looksLikeError = $true; break }
        }
        if (-not $looksLikeError -and $class -eq '#32770') { $looksLikeError = $true }
    }

    if (-not $looksLikeError) { return $true }

    $buttons = [WinDialog]::FindButtons($hWnd, $wantedButtons)
    foreach ($btn in $buttons) {
        $label = ''
        [void][WinDialog]::ClickButton($btn, [ref]$label)
        $key = "$procId|$hWnd|$label"
        if ($seen.Add($key)) {
            $dismissed++
            Write-Host "Dismissed script-error dialog (PID $procId, title='$title', clicked '$label')." -ForegroundColor Yellow
        }
    }

    return $true
}, [IntPtr]::Zero) | Out-Null

if ($dismissed -eq 0) {
    Write-Verbose 'No script-error dialogs found.'
}

return $dismissed
