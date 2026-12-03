# Prepara il PC per compilare Iris: installa il pacchetto ESP32 e le librerie
# nelle versioni con cui il progetto è stato provato. Da eseguire una volta sola.
$ErrorActionPreference = "Continue"
$cli = "$env:LOCALAPPDATA\Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe"
$cfg = "$env:USERPROFILE\.arduinoIDE\arduino-cli.yaml"
if (-not (Test-Path $cli)) { throw "Arduino IDE non trovato: installalo da https://www.arduino.cc/en/software" }
if (-not (Test-Path $cfg)) { throw "Apri l'Arduino IDE almeno una volta, poi chiudilo e rilancia questo script" }

$url = "https://espressif.github.io/arduino-esp32/package_esp32_index.json"
& $cli --config-file $cfg config add board_manager.additional_urls $url
& $cli --config-file $cfg core update-index
Write-Host "Installo il pacchetto esp32 (circa 1,5 GB, ci vuole un po')..."
& $cli --config-file $cfg core install esp32:esp32@4.0.0
& $cli --config-file $cfg lib install "lvgl@9.6.0" "PubSubClient@2.8" "ArduinoJson@7.4.3"
& $cli --config-file $cfg core list
& $cli --config-file $cfg lib list
Write-Host "Fatto. Ora collega lo schermo e lancia: .\build.ps1 -Upload"
