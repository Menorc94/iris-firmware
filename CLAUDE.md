# Iris — note per lavorare sul progetto

Rispondi sempre in **italiano**. Tieni questo file aggiornato a ogni modifica importante e
caricalo su GitHub insieme al resto.

## Cos'è

Iris è un contafilamento per **Bambu Lab A1** su schermo rotondo **Waveshare
ESP32-S3-Touch-LCD-1.28** (ESP32-S3R2, 16 MB flash, 2 MB PSRAM, LCD GC9A01 240×240, touch CST816,
USB tramite bridge **CH343**). Legge lo stato della stampante dal **cloud Bambu via MQTT, solo
lettura**: la stampante NON va in modalità LAN/sviluppatore e Iris non manda MAI comandi
(`CFG_BAMBU_PUSHALL` resta 0). Tiene il conto dei grammi per bobina (esterna o AMS lite) e un
archivio delle bobine tolte. Sensore stanza AHT20 + BMP280 su I2C (SDA GPIO15, SCL GPIO16).

Guida utente completa: `LEGGIMI.md` (cablaggio, configurazione, uso, pubblicazione).

## Firmware (`iris\`)

- Arduino, core **esp32 4.0.0**, **LVGL 9.6.0**, **ArduinoJson 7.4.3**, **PubSubClient 2.8**.
  Arduino_GFX non compila con questo core → driver LCD proprio (`lcd_gc9a01.cpp`).
- Core 1: interfaccia LVGL (`loop()`); core 0: rete (`net.cpp`, task `net`); OTA in un task a parte.
- `config.h`: opzioni, **`FW_VERSION`**, `CFG_OTA_REPO "menorc94/iris-firmware"`, pin sensore.
- `settings.cpp`: Wi-Fi/account/stampante in NVS, blob JSON con CRC in due copie (`cfg_a`/`cfg_b`).
- `model.cpp` stato condiviso e grammi · `archive.cpp` archivio · `bambu_*.cpp` cloud/MQTT ·
  `portal*.cpp` hotspot di configurazione · `webstatus.cpp` pagina http://iris.local ·
  `widget.cpp` stato a ntfy.sh ·
  `ota.cpp` aggiornamento da GitHub · `safety.cpp` anti-blocco · `sensor.cpp`.
- Schermate (tileview, si scorre): **orologio**, **stampa** (+ fine stampa a tutto schermo,
  60 s poi orologio), **filamento** (bobina singola o 4 slot AMS), **archivio**, **impostazioni**
  (Wi-Fi, Stampante, Sensore, Luce; pulsante **Lingua**; pulsanti **Aggiorna** e **Info**). Dialoghi in `ui_dialogs.cpp`
  (bobina nuova con capacità nominale, "È questa?", elenco). Benvenuto e QR in `ui_splash`/`ui_setup`.
- Grafica: identica alle anteprime in `anteprime\`; font Nunito generati (`tools\genfonts_all.ps1`).
  **Regola**: nessuna scritta/pastiglia/pulsante deve uscire dal cerchio o toccare gli anelli
  (margine ≥ 6 px). Colori del filamento sempre reali, mai il rosso delle anteprime.

## Lingue (italiano / inglese)

- **Tutte** le scritte stanno in `iris\i18n_strings.h`: `X(S_ID, "it", "en")` per il firmware
  (si usano con `T(S_ID)`), `W(chiave, "it", "en")` per le pagine web. **Mai testi scritti
  direttamente nel codice** (solo log seriali e chiavi tecniche). I `%s`/`%d` uguali nelle due lingue.
- `i18n.cpp`: lingua attuale, `i18n_change()` la salva in `Settings.lang` ("it"/"en", vuota =
  non scelta → italiano) e manda `EV_LANG_CHANGED`: `ui_rebuild()` ricrea le schermate **senza
  riavvio** (chiude finestre/pagine, torna sulla stessa tile; i timer delle schermate sono creati
  una volta sola). Il ripristino di fabbrica cancella `lang` → scelta iniziale.
- Pagine web (portale hotspot e iris.local): niente testi nell'HTML, usano `data-t`/`t()` con
  `/i18n.js` generato dalla scheda. Il portale ha in cima **Italiano / English** (`POST /api/lang`,
  vale subito anche per lo schermo).
- Date: `S_DAY_*` / `S_MON_*` ("mer 3 dic" / "Wed 3 Dec"). Nomi dei colori tradotti in `model.cpp`.
- Testi inglesi più lunghi: controllare sempre con le catture (`lang en` + `demo X` + `shot`)
  che restino dentro il cerchio; se no accorciare la traduzione.

## Widget iPhone (ntfy.sh)

- `widget.cpp`: task suo (core 0, priorità 1), POST HTTPS a `https://ntfy.sh/<canale>`. **Spento di
  default** (`Settings.widget`); si accende da Info → riga Widget o da iris.local (`POST /api/widget`).
- Canale `Settings.ntfy_topic` = `iris-` + 20 caratteri casuali, creato in `settings_load()` se manca
  (primo avvio, aggiornamento da versioni vecchie, dopo un ripristino).
- Pagina Widget dello schermo: il QR contiene **solo** il nome del canale (25 caratteri = 25x25 moduli,
  75 px = 3 px a modulo: non rimpicciolirlo, la fotocamera non lo leggerebbe).
- Tempi: evento (stampa, bobina) dopo 3 s; 5 min in stampa o se è cambiato qualcosa; 10 min a riposo.
  Non scendere a 5 min fissi: sono 288 al giorno e ntfy.sh gratuito ne accetta **250**.
- `last` (ultima stampa, `model_set_last()`, NVS `spool/last`) e `archive` (dalla più recente, tagliato
  a `W_MAX_BYTES`; `archive_n` = totale).
- JSON < 2 KB, formato descritto in `LEGGIMI.md`: il widget sul telefono dipende dai nomi dei campi,
  non cambiarli. **Mai** dati privati (account, seriale, SSID, IP). Il canale è un segreto
  dell'utente: non scriverlo nel repository.
- ArduinoJson: i buffer `char x[N]` temporanei vanno assegnati con `String(x)`, altrimenti resta solo
  il puntatore. I nomi file passano da `clean_name()` (UTF-8 tagliato → ntfy ne fa un allegato).
- Non deve mai bloccare interfaccia o rete: timeout brevi, nessun invio durante l'OTA.

## Compilare e caricare

```powershell
.\build.ps1                       # solo compilazione
.\build.ps1 -Upload -Port COM3    # compila e carica (schermo dell'utente su COM3)
```
`build.ps1` usa l'arduino-cli dell'Arduino IDE (non è nel PATH). FQBN:
`esp32:esp32:esp32s3:CDCOnBoot=default,FlashSize=16M,PSRAM=enabled,PartitionScheme=app3M_fat9M_16MB`
(partizioni con **due slot OTA app0/app1**: non cambiarle, servono all'aggiornamento).

Verifica senza toccare lo schermo, via seriale 115200 (aprire la porta NON resetta la scheda):
`demo <clock|print|printw|end|spool|ams|archive|confirm|new|list|info|widget|ask|lang|settings|off>`, `shot`
(→ `tools\screenshot.ps1 -Port COM3 -Demo X -Out f.png`), `sim` (stampa simulata, rimette i
grammi), `tile?`, `ota` (controllo aggiornamenti), `setg <slot> <grammi>`, `lang it|en` (cambia e salva la lingua). Per riavviare: impulso su RTS.

## Pubblicare una nuova versione (pulsante "Aggiorna")

1. Aumenta `FW_VERSION` in `iris\config.h` (es. `1.0.1`; sempre crescente).
2. Compila; i file della release: `iris.bin` (= `build\iris.ino.bin`, quello che scarica il
   pulsante Aggiorna) + `iris-bootloader.bin`, `iris-partitions.bin`, `iris-boot_app0.bin`,
   `manifest.json` (per il web flasher). `tools\release.ps1` li prepara in `release\vX.Y.Z\`.
3. Commit e push su `main`, poi release con tag `vX.Y.Z` uguale a FW_VERSION:
   `gh release create vX.Y.Z release\vX.Y.Z\* --title "Iris vX.Y.Z" --notes "..."`
   (oppure solo `git tag vX.Y.Z; git push origin vX.Y.Z`: l'Action `release.yml` compila e
   crea la release da sola se non esiste).
4. L'Action `pages.yml` pubblica il web flasher (https://menorc94.github.io/iris-firmware/) con
   i file dell'ultima release; gira sul ramo main (Pages non accetta deploy dai tag: niente trigger
   `release`) dopo `release.yml` (che parte anche con `gh release create`), a ogni modifica di `docs/` o a mano.

## Web flasher (prima installazione)

- `docs\index.html`: pagina italiano/inglese con **ESP Web Tools** (versione fissa nell'URL unpkg),
  pulsante "Installa Iris" / "Install Iris" (`slot="activate"`), 3 passi (Chrome/Edge, cavo
  USB-C, Installa) e l'aiuto BOOT/RESET se il PC non vede la scheda.
- `manifest.json` con `"new_install_prompt_erase": false`: ESP Web Tools cancella **sempre**
  tutta la scheda prima di installare (verificato nel codice di ESP Web Tools 10.5.2: senza
  Improv e con false → `_startInstall(true)`). Lo generano `tools\release.ps1` e `release.yml`:
  tenerli uguali.

Iris legge il tag dal **redirect** di `releases/latest/download/iris.bin` (niente `api.github.com`: con la
richiesta HTTP/1.0 la risposta da 10 KB si troncava a ~2,7 KB, errore delle versioni fino alla 1.2.1) e lo
confronta con FW_VERSION: quindi **`iris.bin` deve esserci in ogni release**. Se più nuovo lo scarica
(HTTPS col bundle di certificati del core, redirect seguiti) e lo scrive nello slot libero.
Ogni passo ha 3 tentativi. Il TLS usa solo memoria **interna** (~40 KB a connessione; sotto ~75 KB liberi fallisce
con codice -141): durante il download Bambu e il widget si fermano (`ota_pause_*`, `widget_busy()`).
Verifica: comando seriale `ota`. Una versione già pubblicata non si modifica: si pubblica un numero nuovo.

## Anti-blocco e ripristino — da non rompere

- **Rollback OTA**: `verifyRollbackLater()` → true; il firmware nuovo si conferma in `ota_loop()`
  dopo 30 s con Wi-Fi (o 10 min). Se si riavvia prima, il bootloader torna al vecchio.
- **Contatore avvii** (`safety.cpp`, NVS `boot/fails`): +1 a ogni avvio, azzerato 10 s dopo che
  l'orologio è comparso senza niente sopra. A 3 → cancella la configurazione. I riavvii voluti
  passano da `safety_restart()` (non contano). Attenzione a non rendere irraggiungibile
  `ui_clock_visible()`, altrimenti al 3° avvio si perde la configurazione dell'utente.
- **Watchdog**: loop interfaccia 10 s (`enableLoopWDT`), task di rete 3 min. Operazioni lunghe
  nel loop devono chiamare `esp_task_wdt_reset()` (es. la cattura schermo).
- Tempi letti da due core: confrontare le differenze di `millis()` **con il segno** (in `safety_loop()` la
  versione senza segno faceva riavviare Iris a caso).
- **Ripristino di emergenza**: dito sullo schermo 5 s all'accensione → "Ripristino…".
- **Ripristino di fabbrica**: Impostazioni → Info → tenere premuto 3 s (anello) → "Vuoi davvero
  ripristinare Iris?" No (grande) / Sì (piccolo), annullo automatico dopo 10 s. Cancella
  Wi-Fi/account/stampante (e canale del widget, che torna spento), grammi e archivio restano.
- **Salvataggio sicuro** della configurazione e controllo di validità all'avvio
  (rovinata/incompleta → configurazione dal telefono). Timeout su Wi-Fi (40 s), TLS (20 s),
  MQTT (15 s), HTTP; il sensore assente non blocca (mostra `--`).
- Non rompere mai: sola lettura verso la stampante, configurazione dal telefono (hotspot "Iris"
  + QR), conteggio grammi senza doppi conteggi, archivio, schermata fine stampa che non si riapre
  con lo stato "finito".

## Repository pubblico

https://github.com/menorc94/iris-firmware è **pubblico**: nel codice niente password Wi-Fi,
token, email, numeri di serie o altri dati personali (si inseriscono dal telefono e restano
nella memoria dello schermo). Prima di ogni push controlla con una ricerca; eventuali file con
credenziali vanno in `iris/secrets.h` (escluso da `.gitignore`).
