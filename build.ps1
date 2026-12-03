# Compila (e opzionalmente carica) lo sketch con arduino-cli.
#   .\build.ps1                 solo compilazione
#   .\build.ps1 -Upload         compila e carica (porta auto o -Port COM3)
#   .\build.ps1 -Upload -Monitor  ...e apre il monitor seriale
param(
  [switch]$Upload,
  [switch]$Monitor,
  [string]$Port = ""
)
# "Continue": arduino-cli scrive i warning su stderr, che con "Stop" interromperebbe lo script
$ErrorActionPreference = "Continue"

$cli    = "$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
$cfg    = "$env:USERPROFILE\.arduinoIDE\arduino-cli.yaml"
$root   = $PSScriptRoot
$sketch = Join-Path $root "iris"
$out    = Join-Path $root "build"

# ESP32-S3R2: 16MB flash, 2MB PSRAM quad. La USB della scheda passa da un
# bridge CH343 -> Serial resta sulla UART0 (CDCOnBoot disattivato).
$fqbn = "esp32:esp32:esp32s3:CDCOnBoot=default,FlashSize=16M,PSRAM=enabled,PartitionScheme=app3M_fat9M_16MB"

# LVGL cerca lv_conf.h accanto alla sua cartella in libraries\
$libDir = "$env:USERPROFILE\Documents\Arduino\libraries"
Copy-Item (Join-Path $root "lv_conf.h") (Join-Path $libDir "lv_conf.h") -Force

if (-not $Port -and ($Upload -or $Monitor)) {
  $boards = & $cli --config-file $cfg board list --format json | ConvertFrom-Json
  $esp = $boards.detected_ports | Where-Object { @("0x303A", "0x1A86") -contains $_.port.properties.vid } | Select-Object -First 1
  if ($esp) { $Port = $esp.port.address } else { throw "ESP32-S3 non trovato: specifica -Port COMx" }
}

& $cli --config-file $cfg compile --fqbn $fqbn --output-dir $out $sketch
if ($LASTEXITCODE -ne 0) { throw "Compilazione fallita" }

if ($Upload) {
  Write-Host "Caricamento su $Port..."
  & $cli --config-file $cfg upload --fqbn $fqbn -p $Port --input-dir $out $sketch
  if ($LASTEXITCODE -ne 0) { throw "Upload fallito" }
}

if ($Monitor) {
  & $cli --config-file $cfg monitor -p $Port -c baudrate=115200
}
