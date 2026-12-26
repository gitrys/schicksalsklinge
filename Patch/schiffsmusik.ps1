# schiffsmusik.ps1 - Schiffsmusik (Fix 415): legt die eigene Musikdatei als CD-Titel 16 bereit.
# Aufgerufen von den Startdateien der Bugfix-Fassung. HIER, GOG und BUILD kommen als Umgebungsvariablen.
# Gesucht wird TRACK16.WAV oder die unveraenderte dsa1mus_2021-04-26.zip, der Spielordner wird nur gelesen.
# Aus der ZIP wird nur TRACK16.WAV gelesen und geprueft, nichts daraus wird ausgefuehrt.
# Ausgabe: Pfad der CD-Beschreibung. Klappt etwas nicht, kommt keine Ausgabe und es bleibt bei game.inst.
$ErrorActionPreference = 'Stop'
try {
    $inst = Join-Path $env:GOG 'game.inst'
    if (-not (Test-Path -LiteralPath $inst)) { exit }
    $orte = @($env:HIER, $env:GOG, $env:DSA_SCHIFFSMUSIK | Where-Object { $_ })
    $tri = Join-Path $env:HIER '..\..'
    if (Test-Path -LiteralPath (Join-Path $tri 'NORDLANDTRILOGIE.EXE')) { $orte += (Join-Path $env:HIER '..'), $tri }
    $wav = $null
    foreach ($name in 'TRACK16.WAV', 'dsa1mus_2021-04-26.zip') {
        foreach ($ort in $orte) {
            $datei = Join-Path $ort $name
            if ($wav -or -not (Test-Path -LiteralPath $datei -PathType Leaf)) { continue }
            $datei = (Resolve-Path -LiteralPath $datei).ProviderPath
            if ($name -like '*.WAV') { $wav = [IO.File]::ReadAllBytes($datei); continue }
            Add-Type -AssemblyName System.IO.Compression.FileSystem
            $zip = [IO.Compression.ZipFile]::OpenRead($datei)
            try {
                $e = $zip.GetEntry('TRACK16.WAV')
                if ($e -and $e.Length -eq 7895708) {
                    $aus = New-Object IO.MemoryStream
                    $ein = $e.Open(); $ein.CopyTo($aus); $ein.Close()
                    $b = $aus.ToArray()
                    $sha = [BitConverter]::ToString([Security.Cryptography.SHA256]::Create().ComputeHash($b)) -replace '-', ''
                    if ($b.Length -eq 7895708 -and $sha -eq '311D5FDCD1281C1AD4E0E9714C7875A066D41A7878CE7F0034C6E7D25EC981D3') { $wav = $b }
                }
            } finally { $zip.Dispose() }
        }
    }
    if (-not $wav) { exit }

    # nur PCM, 44100 Hz, stereo, 16 Bit; die Toene als ganze CD-Sektoren zu 2352 Byte
    $text = [Text.Encoding]::ASCII
    if ($wav.Length -lt 44 -or $text.GetString($wav, 0, 4) -ne 'RIFF' -or $text.GetString($wav, 8, 4) -ne 'WAVE') { exit }
    $pos = 12; $passt = $false; $laenge = 0
    while ($pos + 8 -le $wav.Length) {
        $art = $text.GetString($wav, $pos, 4); $n = [BitConverter]::ToUInt32($wav, $pos + 4); $pos += 8
        if ($n -gt $wav.Length - $pos) { exit }
        if ($art -eq 'fmt ') {
            $passt = $n -ge 16 -and [BitConverter]::ToUInt16($wav, $pos) -eq 1 -and [BitConverter]::ToUInt16($wav, $pos + 2) -eq 2 -and
                [BitConverter]::ToUInt32($wav, $pos + 4) -eq 44100 -and [BitConverter]::ToUInt16($wav, $pos + 14) -eq 16
        }
        if ($art -eq 'data') { $laenge = [int]$n; break }
        $pos += $n + ($n % 2)
    }
    if (-not $passt -or $laenge -lt 2352 * 300) { exit }
    $roh = New-Object byte[] ([int][Math]::Ceiling($laenge / 2352) * 2352)
    [Array]::Copy($wav, $pos, $roh, 0, $laenge)

    # eigene CD-Beschreibung: die Dateien von GOG mit vollem Pfad, dazu Titel 16
    $ansi = [Text.Encoding]::Default
    $zeilen = @(); $titel = 0
    foreach ($z in [IO.File]::ReadAllLines($inst, $ansi)) {
        if ($z -match '^\s*FILE\s+"([^"]+)"\s*(\S+)') {
            $d = if ([IO.Path]::IsPathRooted($matches[1])) { $matches[1] } else { Join-Path $env:GOG $matches[1] }
            if (-not (Test-Path -LiteralPath $d -PathType Leaf)) { exit }
            $z = 'FILE "' + $d + '" ' + $matches[2]
        }
        if ($z -match '^\s*TRACK\s+(\d+)') { $titel = [int]$matches[1] }
        $zeilen += $z
    }
    if ($titel -ne 15) { exit }
    $ordner = Join-Path $env:BUILD 'Schiffsmusik'
    [void](New-Item -ItemType Directory -Force -Path $ordner)
    $bin = Join-Path $ordner 'TITEL16.BIN'; $cue = Join-Path $ordner 'SCHICK16.CUE'
    $zeilen += ('FILE "' + $bin + '" BINARY'), '  TRACK 16 AUDIO', '    INDEX 01 00:00:00'
    $md5 = [Security.Cryptography.MD5]::Create()
    if (-not (Test-Path -LiteralPath $bin) -or
        [BitConverter]::ToString($md5.ComputeHash([IO.File]::ReadAllBytes($bin))) -ne [BitConverter]::ToString($md5.ComputeHash($roh))) {
        [IO.File]::WriteAllBytes($bin, $roh)
    }
    [IO.File]::WriteAllLines($cue, [string[]]$zeilen, $ansi)
    $cue
} catch { }
