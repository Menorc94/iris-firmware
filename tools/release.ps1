# Prepara una nuova versione di Iris da pubblicare su GitHub.
#   .\tools\release.ps1
# 1. legge FW_VERSION da iris\config.h
# 2. compila
# 3. mette in release\v<versione>\ i file da allegare alla release GitHub:
#      iris.bin                    firmware per l'aggiornamento dal pulsante "Aggiorna" (OTA)
#      iris-bootloader.bin, iris-partitions.bin, iris-boot_app0.bin, manifest.json
#                                  servono solo al web flasher (prima installazione)
# 4. se è installato GitHub CLI (gh) e hai fatto "gh auth login", crea anche la release.
$ErrorActionPreference = "Stop"
$root = Split-Path $PSScriptRoot -Parent
Set-Location $root

$cfg = Get-Content "iris\config.h" -Raw
if ($cfg -notmatch '#define FW_VERSION\s+"([0-9]+\.[0-9]+\.[0-9]+)"') { throw "FW_VERSION non trovata in iris\config.h" }
$ver = $Matches[1]
if ($cfg -notmatch '#define CFG_OTA_REPO\s+"([^"]+)"') { throw "CFG_OTA_REPO non trovato" }
$repo = $Matches[1]
Write-Host "Versione $ver per $repo"

& "$root\build.ps1"
if ($LASTEXITCODE -ne 0) { throw "Compilazione fallita" }

$out = Join-Path $root "release\v$ver"
New-Item -ItemType Directory -Force $out | Out-Null
$core = Get-ChildItem "$env:LOCALAPPDATA\Arduino15\packages\esp32\hardware\esp32" -Directory | Sort-Object Name | Select-Object -Last 1
Copy-Item "build\iris.ino.bin" "$out\iris.bin" -Force
Copy-Item "build\iris.ino.bootloader.bin" "$out\iris-bootloader.bin" -Force
Copy-Item "build\iris.ino.partitions.bin" "$out\iris-partitions.bin" -Force
Copy-Item "$($core.FullName)\tools\partitions\boot_app0.bin" "$out\iris-boot_app0.bin" -Force

# Manifest per ESP Web Tools (ESP32-S3: bootloader a 0x0).
# new_install_prompt_erase = false: ESP Web Tools cancella tutta la scheda prima di installare (sblocca anche le schede bloccate)
$manifest = [ordered]@{
  name = "Iris"; version = $ver; new_install_prompt_erase = $false   # false = cancella SEMPRE tutto prima di installare
  builds = @([ordered]@{ chipFamily = "ESP32-S3"; parts = @(
        @{ path = "iris-bootloader.bin"; offset = 0 },
        @{ path = "iris-partitions.bin"; offset = 32768 },
        @{ path = "iris-boot_app0.bin"; offset = 57344 },
        @{ path = "iris.bin"; offset = 65536 }) })
}
[IO.File]::WriteAllText("$out\manifest.json", ($manifest | ConvertTo-Json -Depth 6), (New-Object Text.UTF8Encoding $false))

# Il web flasher (GitHub Pages) prende i file dall'ultima release: workflow pages.yml

Write-Host "`nFile pronti in $out"
Get-ChildItem $out | ForEach-Object { "  {0,-22} {1,10:N0} byte" -f $_.Name, $_.Length }

if (Get-Command gh -ErrorAction SilentlyContinue) {
  $notes = Read-Host "Note della release (invio per nessuna)"
  gh release create "v$ver" "$out\iris.bin" "$out\iris-bootloader.bin" "$out\iris-partitions.bin" `
    "$out\iris-boot_app0.bin" "$out\manifest.json" --repo $repo --title "Iris v$ver" --notes "$notes"
  if ($LASTEXITCODE -eq 0) { Write-Host "Release v$ver pubblicata: gli schermi la trovano col pulsante Aggiorna." }
} else {
  Write-Host "`nGitHub CLI non installato: crea la release a mano (vedi LEGGIMI, `"Pubblicare un aggiornamento`")."
  Write-Host "  https://github.com/$repo/releases/new   tag: v$ver   allega almeno iris.bin"
}
