"""Tears of the Keyblade: "Make bug report.bat" + make_bug_report.ps1 (s324 polish, gap audit L1 / LOKBUGS row 4).

A port of Legend of Kairi's bug report (D:/SoraBotW/src/sw-a41 tools/installer/gameside.py BUGREPORT / BUGREPORT_PS /
bugreport_text, s183 .. s293), with Tears' names and files. Double-clicked after something went wrong it puts ONE zip on the
player's Desktop: the game's logs (logs\\*.log), the install's logs (build-cache\\logs\\*.log), manifest.json,
keyblade-install.json, totk.ini, the launchers, a listing of sora-data\\ (names + sizes only), a systeminfo.txt (Windows,
CPU, RAM, graphics card + driver, free disk) and the graphics driver's own report (vulkaninfo). No saves, no game files.
Every text file is scrubbed first (Windows user name, this PC's name, IP addresses); a file that cannot be scrubbed is left
out and scrub_notes.txt says so. LoK's behaviour kept: the long-path fix for an 8.3 %~dp0, copies of files the game still
holds open (last 40 MB), the two vulkaninfo tries with a time limit (s293: a hung driver never stops the zip), the zip
written entry by entry from the scrubbed bytes only, the stage folder in %TEMP% removed after.
Tears differences: no Savage Wind folder (Tears' settings totk.ini sit in the install folder), the zip's name and last line name Tears and its GitHub issues page
(no personal name, as the on-screen notice of sora_totk_diag.h), test switches TOK_BUGREPORT_* instead of KAIRI_BUGREPORT_*.
(s328 tinvite) Multiplayer scrub = LoK's: the copy of the Multiplayer launcher loses the values after PEERS= / ROOMKEY= / NET_KEY= /
PLAYERNAME= / NET_NAME= (not a %variable%, not empty), and every file loses ROOMKEY / PLAYERNAME / SORA_NET_KEY / SORA_NET_PEERS /
SORA_NET_NAME values (so a hand edit or a totk.ini line cannot leak the room key, the friends' names or the player name); IPs were
already scrubbed. No join codes exist in Tears.
The .bat sets only SORA_ROOT (= its own folder) and runs the .ps1 with -File: no path is ever put on a command line.
"""
import brand

BUGREPORT = brand.BUGREPORT
BUGREPORT_PS1 = brand.BUGREPORT_PS1

PS = r'''$ErrorActionPreference = 'Continue'
# Tears of the Keyblade bug report (written by the installer; Legend of Kairi's make_bug_report.ps1 with Tears' files)
# the .bat's %~dp0 may be an 8.3 short path (C:\PROGRA~1\...): resolve every part to its long name, so names cut from it are right
function Get-LongPath([string]$p) {
    $p = [IO.Path]::GetFullPath($p).TrimEnd('\')
    $r = [IO.Path]::GetPathRoot($p).TrimEnd('\')
    $cur = $r
    foreach ($c in $p.Substring($r.Length).Split('\')) {
        if (-not $c) { continue }
        $next = $null
        try { $m = @([IO.Directory]::GetFileSystemEntries($cur + '\', $c)); if ($m.Count -ge 1) { $next = $m[0] } } catch { }
        if ($next) { $cur = $next } else { $cur = $cur + '\' + $c }
    }
    return $cur
}
$root = Get-LongPath $env:SORA_ROOT
$stamp = Get-Date -Format 'yyyy-MM-dd_HH-mm-ss'
$desk = [Environment]::GetFolderPath('Desktop')
if (-not $desk -or -not (Test-Path -LiteralPath $desk)) { $desk = Join-Path $env:USERPROFILE 'Desktop' }
if (-not (Test-Path -LiteralPath $desk)) { $desk = $root }
if ($env:TOK_BUGREPORT_DIR -and (Test-Path -LiteralPath $env:TOK_BUGREPORT_DIR)) { $desk = $env:TOK_BUGREPORT_DIR }   # (tests)
$zip = Join-Path $desk ('Tears of the Keyblade bug report ' + $stamp + '.zip')
$stage = Join-Path ([IO.Path]::GetTempPath()) ('tears_bugreport_' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $stage -Force | Out-Null
$notes = New-Object System.Collections.ArrayList

# copy a file even while the game still has it open for writing; a file over 40 MB keeps only its last 40 MB
function Copy-Shared([string]$src, [string]$dst) {
    try {
        $share = [IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete
        $in = New-Object IO.FileStream($src, [IO.FileMode]::Open, [IO.FileAccess]::Read, $share)
        try {
            $max = 40MB
            if ($in.Length -gt $max) { $in.Seek(-$max, [IO.SeekOrigin]::End) | Out-Null }
            $out = [IO.File]::Create($dst)
            try { $in.CopyTo($out) } finally { $out.Dispose() }
        } finally { $in.Dispose() }
        return $true
    } catch { [void]$notes.Add('could not copy ' + $src + ': ' + $_.Exception.Message); return $false }
}
function Put-Files([string]$dir, [string]$filter, [string]$sub) {
    if (-not (Test-Path -LiteralPath $dir)) { [void]$notes.Add('missing folder: ' + $dir); return }
    $items = @(Get-ChildItem -LiteralPath $dir -Filter $filter -File -ErrorAction SilentlyContinue)
    if ($items.Count -eq 0) { [void]$notes.Add('no ' + $filter + ' in ' + $dir); return }
    $d = Join-Path $stage $sub
    New-Item -ItemType Directory -Path $d -Force | Out-Null
    foreach ($f in $items) { [void](Copy-Shared $f.FullName (Join-Path $d $f.Name)) }
}

Put-Files (Join-Path $root 'logs') '*.log' 'logs'
Put-Files (Join-Path $root 'build-cache\logs') '*.log' 'install_logs'
Put-Files $root 'manifest.json' 'install_folder'
Put-Files $root 'keyblade-install.json' 'install_folder'
Put-Files $root 'totk.ini' 'install_folder'
Put-Files $root '*.bat' 'launchers'
Put-Files $root '*.ps1' 'launchers'
# (s328 tinvite) the Multiplayer launcher copy's PEERS / ROOMKEY / PLAYERNAME rule runs in the scrub loop below (review328g L4).

# what is installed, by name and size only (no file content): shows a missing or empty data file at a glance
try {
    $dd = Join-Path $root 'sora-data'
    if (Test-Path -LiteralPath $dd) {
        Get-ChildItem -LiteralPath $dd -Recurse -File -ErrorAction SilentlyContinue | Select-Object -First 3000 |
            ForEach-Object { $_.FullName.Substring($root.Length + 1) + '  ' + $_.Length } |
            Set-Content -LiteralPath (Join-Path $stage 'data_listing.txt') -Encoding UTF8
    } else { [void]$notes.Add('no sora-data folder in ' + $root) }
} catch { [void]$notes.Add('data listing failed: ' + $_.Exception.Message) }

# systeminfo.txt
$si = New-Object System.Collections.ArrayList
function Add-Line([string]$t) { [void]$si.Add($t) }
Add-Line ('Tears of the Keyblade bug report ' + $stamp)
Add-Line ('install folder: ' + $root)
try {
    $os = Get-CimInstance Win32_OperatingSystem
    Add-Line ('Windows: ' + $os.Caption + ' ' + $os.Version + ' (build ' + $os.BuildNumber + ', ' + $os.OSArchitecture + ')')
} catch { Add-Line ('Windows: ' + [Environment]::OSVersion.VersionString + ' (details failed: ' + $_.Exception.Message + ')') }
try {
    foreach ($c in @(Get-CimInstance Win32_Processor)) { Add-Line ('CPU: ' + $c.Name.Trim() + ', ' + $c.NumberOfCores + ' cores') }
} catch { Add-Line 'CPU: unknown' }
try {
    $cs = Get-CimInstance Win32_ComputerSystem
    Add-Line ('RAM: ' + [math]::Round($cs.TotalPhysicalMemory / 1GB, 1) + ' GB')
} catch { Add-Line 'RAM: unknown' }
$gpuOk = $false
try {
    foreach ($g in @(Get-CimInstance Win32_VideoController)) {
        $gpuOk = $true
        Add-Line ('GPU: ' + $g.Name + ' | driver ' + $g.DriverVersion + ' (' + $g.DriverDate + ') | status ' + $g.Status)
    }
} catch { Add-Line ('GPU (CIM) failed: ' + $_.Exception.Message) }
if (-not $gpuOk) {
    try {
        $w = & (Join-Path $env:SystemRoot 'System32\wbem\wmic.exe') path win32_VideoController get Name,DriverVersion /format:list 2>$null
        foreach ($l in $w) { if ($l -and $l.Trim()) { Add-Line ('GPU (wmic): ' + $l.Trim()) } }
    } catch { Add-Line 'GPU: unknown' }
}
try {
    $drv = (Get-Item -LiteralPath $root).PSDrive
    if ($drv) { Add-Line ('free disk space on ' + $drv.Name + ': ' + [math]::Round($drv.Free / 1GB, 1) + ' GB') }
} catch { }
foreach ($n in $notes) { Add-Line ('note: ' + $n) }
$si | Set-Content -LiteralPath (Join-Path $stage 'systeminfo.txt') -Encoding UTF8

# vulkaninfo.txt: what the graphics driver itself reports (LoK s235 / s293). The driver installs vulkaninfo.exe in System32; full
# path, own process, time limit (a hung driver must not hang the report). Its output is read through pipes into memory. Try 1 = the
# full report (30 s; what it wrote before it was stopped is kept), try 2 (only when try 1 did not finish or failed) = --summary with
# the implicit layers off (15 s). vulkaninfo_notes.txt says what each try did.
function Run-Limited([string]$exe, [string]$argline, [bool]$noLayers, [int]$ms) {
    $r = @{ out = ''; err = ''; done = $false; code = $null; ms = 0; gone = $true; open = $false; fail = $null }
    try {
        $psi = New-Object Diagnostics.ProcessStartInfo($exe)
        $psi.Arguments = $argline
        $psi.UseShellExecute = $false
        $psi.CreateNoWindow = $true
        $psi.RedirectStandardInput = $true     # closed at once: an old vulkaninfo that waits for a key press gets end-of-input
        $psi.RedirectStandardOutput = $true
        $psi.RedirectStandardError = $true
        $psi.StandardOutputEncoding = [Text.Encoding]::GetEncoding(28591)   # Latin-1: the bytes as they are (the scrub reads them so)
        $psi.StandardErrorEncoding = [Text.Encoding]::GetEncoding(28591)
        if ($noLayers) { $psi.EnvironmentVariables['VK_LOADER_LAYERS_DISABLE'] = '~implicit~' }
        $sw = [Diagnostics.Stopwatch]::StartNew()
        $p = [Diagnostics.Process]::Start($psi)
        try { $p.StandardInput.Close() } catch { }
    } catch { $r.fail = $_.Exception.Message; return $r }
    $rd = @(@{ s = $p.StandardOutput; b = (New-Object Text.StringBuilder); buf = (New-Object char[] 65536); t = $null; eof = $false },
            @{ s = $p.StandardError; b = (New-Object Text.StringBuilder); buf = (New-Object char[] 65536); t = $null; eof = $false })
    # read both pipes until both end and the program is gone, or until $until ms
    function Pump([int]$until) {
        while ($true) {
            $got = $false
            foreach ($x in $rd) {
                if ($x.eof) { continue }
                if ($null -eq $x.t) { try { $x.t = $x.s.ReadAsync($x.buf, 0, $x.buf.Length) } catch { $x.eof = $true; continue } }
                if ($x.t.IsCompleted) {
                    $n = 0
                    try { $n = $x.t.Result } catch { $n = 0 }
                    $x.t = $null
                    if ($n -le 0) { $x.eof = $true } else { if ($x.b.Length -lt 16MB) { [void]$x.b.Append($x.buf, 0, $n) }; $got = $true }
                }
            }
            if ($rd[0].eof -and $rd[1].eof -and $p.HasExited) { return }
            if ($sw.ElapsedMilliseconds -ge $until) { return }
            if (-not $got) { Start-Sleep -Milliseconds 25 }
        }
    }
    Pump $ms
    $r.ms = $sw.ElapsedMilliseconds
    $r.done = $p.HasExited
    if ($r.done) {
        try { $r.code = $p.ExitCode } catch { }
    } else {
        try { $p.Kill() } catch { }
        try { $r.gone = $p.WaitForExit(5000) } catch { $r.gone = $false }   # Kill only asks Windows: wait (5 s at most) until it is really gone
    }
    Pump ([int]$sw.ElapsedMilliseconds + 2000)    # what was still in the pipes (2 s at most: a child it started may hold them open)
    $r.open = -not ($rd[0].eof -and $rd[1].eof)
    $r.out = $rd[0].b.ToString()
    $r.err = $rd[1].b.ToString()
    if (-not $r.open) { try { $p.Dispose() } catch { } }   # pipes still open: no Dispose (closing a pipe with a read still waiting can block)
    return $r
}
function Try-Line([string]$what, $r, [int]$ms) {
    if ($r.fail) { return $what + ': could not start: ' + $r.fail }
    $s = $what + ': '
    if ($r.done) { $s += 'finished in ' + [math]::Round($r.ms / 1000.0, 1) + ' s, exit code ' + $r.code }
    else {
        $s += 'did not finish in ' + [math]::Round($ms / 1000.0) + ' s: stopped'
        if (-not $r.gone) { $s += ' (still running 5 s after it was stopped)' }
    }
    if ($r.open) { $s += '; its output pipes were still open (a child process holds them), the rest of its output is lost' }
    return $s + '; ' + $r.out.Length + ' bytes of output, ' + $r.err.Length + ' bytes of errors'
}
try {
    $vi = Join-Path $env:SystemRoot 'System32\vulkaninfo.exe'
    if ($env:TOK_BUGREPORT_VULKANINFO) { $vi = $env:TOK_BUGREPORT_VULKANINFO }   # (tests) a stand-in that hangs
    $vms = 30000
    if ($env:TOK_BUGREPORT_VK_MS -match '^\d{3,6}$') { $vms = [int]$env:TOK_BUGREPORT_VK_MS }   # (tests)
    if (Test-Path -LiteralPath $vi) {
        $L1v = [Text.Encoding]::GetEncoding(28591)
        $vn = New-Object System.Collections.ArrayList
        Write-Host ('Asking the graphics driver (vulkaninfo), this can take up to ' + [math]::Round(($vms + 29000) / 1000.0) + ' seconds...')
        $r1 = Run-Limited $vi '' $false $vms
        [void]$vn.Add((Try-Line 'try 1, vulkaninfo (full report, Vulkan layers on)' $r1 $vms))
        if (-not $r1.fail) {
            [IO.File]::WriteAllText((Join-Path $stage 'vulkaninfo.txt'), $r1.out, $L1v)
            if ($r1.err.Length -gt 0) { [IO.File]::WriteAllText((Join-Path $stage 'vulkaninfo_err.txt'), $r1.err, $L1v) }
            if (-not $r1.done) { [void]$vn.Add('vulkaninfo.txt holds what it wrote before it was stopped (cut off at the end)') }
        } else {
            [IO.File]::WriteAllText((Join-Path $stage 'vulkaninfo.txt'), ('vulkaninfo failed: ' + $r1.fail), $L1v)
        }
        if (-not $r1.fail -and (-not $r1.done -or $r1.code -ne 0)) {
            Write-Host 'vulkaninfo did not finish: asking for its short summary instead (Vulkan layers off)...'
            $r2 = Run-Limited $vi '--summary' $true 15000
            [void]$vn.Add((Try-Line 'try 2, vulkaninfo --summary (VK_LOADER_LAYERS_DISABLE=~implicit~)' $r2 15000))
            if (-not $r2.fail) {
                [IO.File]::WriteAllText((Join-Path $stage 'vulkaninfo_summary.txt'), $r2.out, $L1v)
                if ($r2.err.Length -gt 0) { [IO.File]::WriteAllText((Join-Path $stage 'vulkaninfo_summary_err.txt'), $r2.err, $L1v) }
            }
        }
        $vn | Set-Content -LiteralPath (Join-Path $stage 'vulkaninfo_notes.txt') -Encoding ASCII
    } else {
        Set-Content -LiteralPath (Join-Path $stage 'vulkaninfo.txt') -Value ('vulkaninfo.exe not found in ' + (Join-Path $env:SystemRoot 'System32')) -Encoding ASCII
    }
} catch {
    try { Set-Content -LiteralPath (Join-Path $stage 'vulkaninfo_notes.txt') -Value ('vulkaninfo failed: ' + $_.Exception.Message) -Encoding ASCII } catch { }
    if (-not (Test-Path -LiteralPath (Join-Path $stage 'vulkaninfo.txt'))) {
        try { Set-Content -LiteralPath (Join-Path $stage 'vulkaninfo.txt') -Value ('vulkaninfo failed: ' + $_.Exception.Message) -Encoding ASCII } catch { }
    }
}
# (tests) a file in the report folder that stays locked while the zip is made: it must be left out with a note, and the zip still made
$testLock = $null
if ($env:TOK_BUGREPORT_TEST_LOCK -match '^[A-Za-z0-9_]{1,40}\.txt$') {
    try {
        $tl = Join-Path $stage $env:TOK_BUGREPORT_TEST_LOCK
        [IO.File]::WriteAllText($tl, 'locked')
        $testLock = New-Object IO.FileStream($tl, [IO.FileMode]::Open, [IO.FileAccess]::ReadWrite, [IO.FileShare]::None)
    } catch { }
}

# privacy scrub: every file in the report folder is read as bytes (Latin-1 keeps the bytes as they are, so UTF-8 text round-trips),
# IP addresses, Windows user names and this PC's name are replaced, and a file that cannot be scrubbed is LEFT OUT of the zip
$scrubExt = @('.log', '.txt', '.bat', '.cmd', '.ps1', '.json', '.ini', '.md', '.csv', '.xml', '.cfg', '.conf', '.yaml', '.yml')
$L1 = [Text.Encoding]::GetEncoding(28591)
$rxOpt = [Text.RegularExpressions.RegexOptions]::IgnoreCase
$rxIp4 = New-Object Text.RegularExpressions.Regex('(?<!\d)(?<!\d\.)(?:(?:25[0-5]|2[0-4]\d|1\d\d|[1-9]?\d)\.){3}(?:25[0-5]|2[0-4]\d|1\d\d|[1-9]?\d)(?!\d)(?!\.\d)')
$rxIp6a = New-Object Text.RegularExpressions.Regex('(?<![0-9A-Fa-f:])(?:[0-9A-Fa-f]{1,4}:){7}[0-9A-Fa-f]{1,4}(?![0-9A-Fa-f:])')
$rxIp6b = New-Object Text.RegularExpressions.Regex('(?<![0-9A-Fa-f:])(?:[0-9A-Fa-f]{1,4}:){2,7}:(?:[0-9A-Fa-f]{1,4}(?::[0-9A-Fa-f]{1,4}){0,5})?(?![0-9A-Fa-f:])')
$rxIp6c = New-Object Text.RegularExpressions.Regex('(?<![0-9A-Fa-f:])fe80::(?:[0-9A-Fa-f]{1,4}(?::[0-9A-Fa-f]{1,4}){0,6})?(?:%\w+)?', $rxOpt)
$rxUsers = New-Object Text.RegularExpressions.Regex('([\\/]Users[\\/]+)[^\\/\r\n"<>|:*?]+', $rxOpt)
$ip4Eval = [Text.RegularExpressions.MatchEvaluator]{ param($m) if ($m.Value -eq '127.0.0.1' -or $m.Value -eq '0.0.0.0') { $m.Value } else { '<ip>' } }
function Latin1-Of([string]$s) { return $L1.GetString([Text.Encoding]::UTF8.GetBytes($s)) }
$wholeWords = New-Object System.Collections.ArrayList
foreach ($pair in @(@($env:USERNAME, '<user>'), @($env:COMPUTERNAME, '<pc>'))) {
    $n = [string]$pair[0]
    if ($n -and $n.Trim().Length -ge 3) {
        $n = $n.Trim()
        foreach ($variant in @($n, (Latin1-Of $n))) {
            $rx = New-Object Text.RegularExpressions.Regex(('(?<![A-Za-z0-9_])' + [regex]::Escape($variant) + '(?![A-Za-z0-9_])'), $rxOpt)
            [void]$wholeWords.Add(@($rx, $pair[1]))
        }
    }
}
# (s328 tinvite, LoK $rxNetName) a room key / friends list / player name that shows up as NAME=value in ANY file (a log line, totk.ini, a
# hand-made copy of a launcher line) goes to the end of its line, unless the value is a %variable% or empty. "peers=3" in a log stays.
# Only a WHOLE %NAME% (the launcher's own TOTK_SORA_NET_KEY=%ROOMKEY%) or an empty value is kept (review328g L5).
$rxMulti = [Text.RegularExpressions.RegexOptions]::IgnoreCase -bor [Text.RegularExpressions.RegexOptions]::Multiline
$rxNetName = New-Object Text.RegularExpressions.Regex('((?:ROOMKEY|PLAYERNAME|SORA_NET_KEY|SORA_NET_PEERS|SORA_NET_NAME)[ \t]*=)(?![ \t]*(?:%[A-Za-z_][A-Za-z0-9_]*%"?|"?)[ \t]*\r?$)[^\r\n]*', $rxMulti)
# (review328g L4) the copy of the Multiplayer launcher: the same rule + PEERS / NET_KEY / NET_NAME, applied in the loop below
$rxLauncher = New-Object Text.RegularExpressions.Regex('((?:PEERS|ROOMKEY|NET_KEY|PLAYERNAME|NET_NAME)[ \t]*=)(?![ \t]*(?:%[A-Za-z_][A-Za-z0-9_]*%"?|"?)[ \t]*\r?$)[^\r\n]*', $rxMulti)
# (review328g M1) the game prints player names in its own shapes: name "X", hello from "X", peer N "X" left, slot N "X",
# [net] peer N joined: X ip:port, clash with X: now N
$rxNameQ = New-Object Text.RegularExpressions.Regex('((?:\bname|hello from|peer \d+|slot \d+:?|clash with) )"[^"\r\n]*"', $rxOpt)
$rxJoined = New-Object Text.RegularExpressions.Regex('(\[net\] peer \d+ joined: ).*?( \S+:\d+)', $rxOpt)
$rxClash = New-Object Text.RegularExpressions.Regex('(clash with ).*?(: now \d+)', $rxOpt)
function Scrub-Text([string]$t) {
    $t = $rxNetName.Replace($t, '${1}<removed>')
    $t = $rxNameQ.Replace($t, '${1}"<name>"')
    $t = $rxJoined.Replace($t, '${1}<name>${2}')
    $t = $rxClash.Replace($t, '${1}<name>${2}')
    $t = $rxUsers.Replace($t, '${1}<user>')
    $t = $rxIp4.Replace($t, $ip4Eval)
    $t = $rxIp6a.Replace($t, '<ip>')
    $t = $rxIp6b.Replace($t, '<ip>')
    $t = $rxIp6c.Replace($t, '<ip>')
    foreach ($w in $wholeWords) { $t = $w[0].Replace($t, $w[1]) }
    return $t
}
$scrubNotes = New-Object System.Collections.ArrayList
$nScrubbed = 0
# (review328g M1) scrub by VALUE too: the player name, room key and friends' host names the player set (any *.bat of the install folder,
# sora_net_name / _key / _peers of totk.ini) and the Windows user name cut to 15 characters (the game cuts the default name there) go
# out of EVERY file wherever they are printed (3 or more characters, matched literally, upper / lower case alike)
function Add-Secret([string]$v, [string]$repl) {
    $v = $v.Trim().Trim('"').Trim()
    if ($v.Length -lt 3 -or $v -match '^%.*%$') { return }
    foreach ($variant in @($v, (Latin1-Of $v))) {
        [void]$wholeWords.Add(@((New-Object Text.RegularExpressions.Regex([regex]::Escape($variant), $rxOpt)), $repl))
    }
}
function Add-SetLine([string]$name, [string]$val) {
    switch -Regex ($name) {
        '^(?i:PEERS|SORA_NET_PEERS)$' { foreach ($pp in $val.Split(',')) { Add-Secret ($pp.Trim() -replace ':\d+$', '') '<peer>' } }
        '^(?i:ROOMKEY|SORA_NET_KEY)$' { Add-Secret $val '<key>' }
        default { Add-Secret $val '<player>' }
    }
}
try {
    $un = [string]$env:USERNAME
    if ($un.Length -gt 15) { Add-Secret $un.Substring(0, 15) '<user>' }
    foreach ($b in @(Get-ChildItem -LiteralPath $root -Filter '*.bat' -File -ErrorAction SilentlyContinue)) {
        $bt = [IO.File]::ReadAllText($b.FullName)
        foreach ($m in [regex]::Matches($bt, '(?im)^[ \t]*set[ \t]+"?[ \t]*(PLAYERNAME|ROOMKEY|PEERS)[ \t]*=([^"\r\n]*)')) { Add-SetLine $m.Groups[1].Value $m.Groups[2].Value }
    }
    $ini = Join-Path $root 'totk.ini'
    if (Test-Path -LiteralPath $ini) {
        foreach ($m in [regex]::Matches([IO.File]::ReadAllText($ini), '(?im)^[ \t]*(sora_net_(?:name|key|peers))[ \t]*=?[ \t]*([^\r\n]*)')) { Add-SetLine $m.Groups[1].Value $m.Groups[2].Value }
    }
} catch { [void]$scrubNotes.Add('could not read the player name / room key to scrub them by value: ' + $_.Exception.Message) }
# the zip is written here, entry by entry, from the SCRUBBED bytes only: a file that cannot be read or scrubbed is not in it
# (scrub_notes.txt says so) and does not stop the zip, even when it cannot be removed from the report folder either
$code = 0
$za = $null
$zfs = $null
$zipErr = $null
try {
    Add-Type -AssemblyName System.IO.Compression -ErrorAction Stop
    $zfs = New-Object IO.FileStream($zip, [IO.FileMode]::Create, [IO.FileAccess]::ReadWrite, [IO.FileShare]::None)
    $za = New-Object IO.Compression.ZipArchive($zfs, [IO.Compression.ZipArchiveMode]::Create)
} catch { $zipErr = $_.Exception.Message }
function Add-Entry([string]$name, [byte[]]$data) {
    if (-not $za -or $zipErr) { return }
    try {
        $e = $za.CreateEntry($name.Replace('\', '/'), [IO.Compression.CompressionLevel]::Optimal)
        $s = $e.Open()
        try { $s.Write($data, 0, $data.Length) } finally { $s.Dispose() }
    } catch { $script:zipErr = $_.Exception.Message }
}
# a file another program has open for a moment (a virus scanner on a fresh file): 3 tries, 0.4 s apart
function Read-Retry([string]$path) {
    for ($i = 0; ; $i++) {
        try { return ,[IO.File]::ReadAllBytes($path) } catch { if ($i -ge 2) { throw }; Start-Sleep -Milliseconds 400 }
    }
}
foreach ($f in @(Get-ChildItem -LiteralPath $stage -Recurse -File -ErrorAction SilentlyContinue)) {
    $rel = $f.FullName.Substring($stage.Length + 1)
    $ok = $false
    try {
        if ($scrubExt -contains $f.Extension.ToLowerInvariant()) {
            $bytes = Read-Retry $f.FullName
            $hasNul = [Array]::IndexOf($bytes, [byte]0) -ge 0
            $u16 = $bytes.Length -ge 2 -and (($bytes[0] -eq 0xFF -and $bytes[1] -eq 0xFE) -or ($bytes[0] -eq 0xFE -and $bytes[1] -eq 0xFF))
            if (-not ($hasNul -and $u16)) {
                $t = $L1.GetString($bytes)
                # a log with stray NUL bytes (a crash or power cut in the middle of a write) is the one the report is for: the NULs
                # are dropped and the rest is scrubbed like any text, instead of leaving the whole log out
                if ($hasNul) { $t = $t.Replace([string][char]0, ''); [void]$scrubNotes.Add('NUL bytes removed: ' + $rel) }
                $t2 = Scrub-Text $t
                if ($rel -like 'launchers\*' -and $f.Extension -ieq '.bat') { $t2 = $rxLauncher.Replace($t2, '${1}<removed>') }
                $sb = $L1.GetBytes($t2)
                # the scrubbed text also goes back into the report folder (it is shown when the zip cannot be made); best effort
                if ($hasNul -or ($t2 -cne $t)) { try { [IO.File]::WriteAllBytes($f.FullName, $sb) } catch { } }
                $ok = $true
                $nScrubbed++
                Add-Entry $rel $sb
            } else { [void]$scrubNotes.Add('left out (not plain text): ' + $rel) }
        } else { [void]$scrubNotes.Add('left out (not a text file type): ' + $rel) }
    } catch { [void]$scrubNotes.Add('left out (could not be read or scrubbed: ' + $_.Exception.Message + '): ' + $rel) }
    if (-not $ok) {
        try { Remove-Item -LiteralPath $f.FullName -Force -ErrorAction Stop } catch { [void]$scrubNotes.Add('could not be removed from the report folder either (still not in the zip): ' + $rel) }
    }
}
[void]$scrubNotes.Insert(0, 'privacy scrub: ' + $nScrubbed + ' text files scrubbed (IP addresses -> <ip>, Windows user / PC name -> <user> <pc>)')
# the notes go through the same scrub: an exception text holds the report folder's path (%TEMP% = the user name)
$snText = Scrub-Text (($scrubNotes -join "`r`n") + "`r`n")
Set-Content -LiteralPath (Join-Path $stage 'scrub_notes.txt') -Value $snText -Encoding UTF8 -NoNewline
Add-Entry 'scrub_notes.txt' ([Text.Encoding]::UTF8.GetBytes($snText))
if ($testLock) { try { $testLock.Dispose() } catch { } }

try {
    if ($za) { $za.Dispose() }
    if ($zfs) { $zfs.Dispose() }
} catch { if (-not $zipErr) { $zipErr = $_.Exception.Message } }
try {
    if ($zipErr) {
        try { if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force } } catch { }
        throw $zipErr
    }
    Write-Host ''
    Write-Host 'Done. The bug report is here:'
    Write-Host ('  ' + $zip)
    Write-Host 'Attach that one file to an issue on https://github.com/tvllerr/tears-of-the-keyblade/issues (or send it to whoever'
    Write-Host 'sent you the mod) and say what you saw. It holds no save files and no game files.'
} catch {
    Write-Host ''
    Write-Host ('Could not make the zip: ' + $_.Exception.Message)
    Write-Host ('The collected files are in: ' + $stage)
    $code = 1
    $stage = $null
}
if ($stage) { Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue }
exit $code
'''


def bat_text():
    """"Make bug report.bat" (CRLF, ascii): sets SORA_ROOT (its own folder) and runs make_bug_report.ps1 next to it with -File.
    Nothing is ever put on a command line but the script's own path (LoK bugreport_text without the Savage Wind folder)."""
    L = ["@echo off",
         "rem %s - Make bug report. Written by the installer; installing again rewrites this file." % brand.NAME,
         "rem Double-click it after something went wrong: it puts ONE zip on your Desktop (game logs, install logs, the launchers,",
         "rem totk.ini and a systeminfo.txt with Windows / graphics card / driver / RAM). No saves, no game files.",
         "setlocal",
         'set "SORA_ROOT=%~dp0"',
         r'set "PS=%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe"',
         r'if not exist "%PS%" set "PS=C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe"',
         'if not exist "%~dp0' + BUGREPORT_PS1 + '" (',
         "    echo " + BUGREPORT_PS1 + " is missing next to this file. Start Install %s again." % brand.NAME,
         "    pause",
         "    exit /b 1",
         ")",
         "echo Making the %s bug report, one moment..." % brand.NAME,
         '"%PS%" -NoProfile -ExecutionPolicy Bypass -File "%~dp0' + BUGREPORT_PS1 + '"',
         "echo.",
         "pause",
         "exit /b 0"]
    return "\r\n".join(L) + "\r\n"


def ps_text():
    """make_bug_report.ps1 (ASCII, CRLF)"""
    return "\r\n".join(PS.rstrip("\n").split("\n")) + "\r\n"
