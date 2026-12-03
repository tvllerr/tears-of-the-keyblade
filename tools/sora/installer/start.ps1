# Tears of the Keyblade: starts the installer window (Install Tears of the Keyblade.cmd runs this with -File).
# The release carries no python of its own: it uses the one in the player's TotK Recomp build kit (which it needs anyway to build
# totk.exe). That install is found through TotK Recomp's own setup.json (%LOCALAPPDATA%\TotK Recomp\setup.json "dest", only read);
# when it is not there, a folder picker asks for it. Nothing is written by this script.
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$root = (Resolve-Path (Join-Path $here '..\..')).Path
$title = 'Tears of the Keyblade'

function Test-TotK([string]$d) {
    return $d -and (Test-Path -LiteralPath (Join-Path $d 'totk-install.json')) -and
           (Test-Path -LiteralPath (Join-Path $d 'build-kit\python\pythonw.exe'))
}

$totk = ''
try {
    $sj = Join-Path $env:LOCALAPPDATA 'TotK Recomp\setup.json'
    if (Test-Path -LiteralPath $sj) {
        $d = (Get-Content -LiteralPath $sj -Raw | ConvertFrom-Json).dest
        if (Test-TotK $d) { $totk = $d }
    }
} catch { }
if (-not $totk) {
    Add-Type -AssemblyName System.Windows.Forms
    [System.Windows.Forms.MessageBox]::Show("Choose the folder TotK Recomp installed the game into (the one with totk.exe).",
        $title) | Out-Null
    $dlg = New-Object System.Windows.Forms.FolderBrowserDialog
    $dlg.Description = 'Your TotK Recomp folder (the one with totk.exe)'
    if ($dlg.ShowDialog() -ne [System.Windows.Forms.DialogResult]::OK) { exit 1 }
    if (-not (Test-TotK $dlg.SelectedPath)) {
        # (s321 tester report) say WHICH part is missing, and the TotK Recomp release the folder has (Tears needs 0.5.2-rc1)
        $sel = $dlg.SelectedPath
        $why = "no totk-install.json in it (pick the folder that has totk.exe and totk-install.json)"
        $ij = Join-Path $sel 'totk-install.json'
        if (Test-Path -LiteralPath $ij) {
            $rel = ''
            try { $rel = [string](Get-Content -LiteralPath $ij -Raw | ConvertFrom-Json).release } catch { }
            if ($rel -and -not $rel.StartsWith('0.5.2-rc1')) {
                $why = "it is TotK Recomp $rel, and Tears of the Keyblade needs TotK Recomp 0.5.2-rc1"
            } else {
                $why = "its build-kit\python\pythonw.exe is missing (TotK Recomp's build kit; reinstall TotK Recomp 0.5.2-rc1)"
            }
        }
        [System.Windows.Forms.MessageBox]::Show("That folder can't be used: $why.`n`n" +
            "Install TotK Recomp 0.5.2-rc1, then start Install Tears of the Keyblade again and pick its folder.", $title) | Out-Null
        exit 1
    }
    $totk = $dlg.SelectedPath
}
$py = Join-Path $totk 'build-kit\python\pythonw.exe'
$run = "import os, runpy, sys; p = sys.argv[1]; sys.path.insert(0, os.path.dirname(p)); sys.argv = sys.argv[1:]; runpy.run_path(p, run_name='__main__')"
Start-Process -FilePath $py -WorkingDirectory $root -ArgumentList @('-c', ('"' + $run + '"'),
    ('"' + (Join-Path $here 'keyblade_setup.py') + '"'), '--root', ('"' + $root + '"'), '--totk', ('"' + $totk + '"'))
