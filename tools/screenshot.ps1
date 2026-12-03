# Cattura lo schermo di Iris via seriale e lo salva come PNG (strumento di sviluppo).
#   .\tools\screenshot.ps1 -Port COM3 -Demo print -Out shot.png
#   -Demo: clock|print|printw|end|spool|ams|archive|confirm|new|settings|off (facoltativo)
param([string]$Port = "COM3", [string]$Demo = "", [string]$Out = "shot.png", [int]$Wait = 1500)
$ErrorActionPreference = "Stop"
Add-Type -AssemblyName System.Drawing
$p = New-Object System.IO.Ports.SerialPort $Port, 115200
$p.ReadBufferSize = 2MB
$p.ReadTimeout = 20000
$p.DtrEnable = $false; $p.RtsEnable = $false   # non resettare la scheda
$p.Open()
try {
  $p.DiscardInBuffer()
  if ($Demo) { $p.Write("demo $Demo`n"); Start-Sleep -Milliseconds $Wait }
  $p.Write("shot`n")
  do { $l = $p.ReadLine() } until ($l -match "^SHOT (\d+) (\d+)")
  $w = [int]$Matches[1]; $h = [int]$Matches[2]
  $bmp = New-Object System.Drawing.Bitmap $w, $h
  for ($y = 0; $y -lt $h; $y++) {
    # Le righe di log degli altri task possono infilarsi in mezzo: si saltano
    do { $l = $p.ReadLine().Trim() } until ($l.Length -eq $w * 4 -and $l -match "^[0-9A-F]+$")
    for ($x = 0; $x -lt $w; $x++) {
      $v = [Convert]::ToInt32($l.Substring($x * 4, 4), 16)
      $r = ($v -shr 11) -band 0x1F; $g = ($v -shr 5) -band 0x3F; $b = $v -band 0x1F
      $bmp.SetPixel($x, $y, [System.Drawing.Color]::FromArgb(($r * 527 + 23) -shr 6, ($g * 259 + 33) -shr 6, ($b * 527 + 23) -shr 6))
    }
  }
  $bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
  $bmp.Dispose()
  Write-Host "Salvato $Out"
} finally { $p.Close() }
