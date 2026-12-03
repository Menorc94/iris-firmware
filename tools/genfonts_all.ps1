# Rigenera tutti i font del progetto (serve solo se si cambiano dimensioni o caratteri).
# Font: Nunito (SIL Open Font License), file statici in tools\fonts (Regular 400, ExtraBold 800).
$ErrorActionPreference = "Stop"
Set-Location (Split-Path $PSScriptRoot -Parent)
$reg = "$PSScriptRoot\fonts\Nunito-400.ttf"
$bold = "$PSScriptRoot\fonts\Nunito-800.ttf"
$latin = @("0x20-0x7E", "0xA0-0xFF", "0x2022", "0x2026")   # ASCII + Latin-1 (accenti, °, ·) + • + …
$g = "$PSScriptRoot\genfont.ps1"

# Testi
& $g -Ttf $reg  -Size 14 -Name font_r14 -Ranges $latin -Out iris\font_r14.c
& $g -Ttf $bold -Size 12 -Name font_b12 -Ranges $latin -Out iris\font_b12.c   # nomi lunghi negli slot AMS
& $g -Ttf $bold -Size 15 -Name font_b15 -Ranges $latin -Out iris\font_b15.c
& $g -Ttf $bold -Size 18 -Name font_b18 -Ranges $latin -Out iris\font_b18.c
& $g -Ttf $bold -Size 26 -Name font_b26 -Ranges $latin -Out iris\font_b26.c
# "Completata!" / "Interrotta" con contorno: due font con lo stesso Pad si sovrappongono esatti
& $g -Ttf $bold -Size 30 -Name font_b30  -Ranges @("0x20-0x7E") -Pad 4 -Out iris\font_b30.c
& $g -Ttf $bold -Size 30 -Name font_b30o -Ranges @("0x20-0x7E") -Pad 4 -Stroke 4 -Out iris\font_b30o.c

# Numeri
& $g -Ttf $bold -Size 32 -Name font_n32 -Ranges @("0x20", "0x2C-0x2D", "0x30-0x39", "0x3F") -Out iris\font_n32.c
& $g -Ttf $bold -Size 54 -Name font_n54 -Ranges @("0x20", "0x2D", "0x30-0x3A") -Out iris\font_n54.c
& $g -Ttf $bold -Size 64 -Name font_n64  -Ranges @("0x20", "0x25", "0x2D", "0x30-0x39") -Pad 4 -Out iris\font_n64.c
& $g -Ttf $bold -Size 64 -Name font_n64o -Ranges @("0x20", "0x25", "0x2D", "0x30-0x39") -Pad 4 -Stroke 4 -Out iris\font_n64o.c
