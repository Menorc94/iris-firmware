# Iris: contafilamento per Bambu Lab A1

Schermo rotondo Waveshare **ESP32-S3-Touch-LCD-1.28** che legge lo stato della stampante
dal cloud Bambu Lab (sola lettura, la stampante **non** va in modalità LAN/sviluppatore)
e tiene il conto dei grammi rimasti su ogni bobina.

Il firmware è uguale per tutti: Wi-Fi, account Bambu e stampante **non sono nel codice**.
Si impostano dal telefono al primo avvio. Per un secondo schermo basta caricare lo stesso
firmware e configurarlo.

---

## Caricare Iris su un secondo schermo (es. per un amico con A1 + AMS lite)

> **Il modo più semplice è il web flasher** (vedi *Prima installazione dal browser* più sotto):
> non serve installare niente. I passi qui sotto servono solo a chi vuole compilare da sé.

### 1. Prepara il PC (una volta sola, Windows)

1. Installa l'**Arduino IDE** da <https://www.arduino.cc/en/software>, aprilo una volta e chiudilo.
2. Copia sul PC l'intera cartella del progetto (questa cartella, con `iris\`, `build.ps1`, `setup.ps1`...).
3. Apri **PowerShell** dentro la cartella (dall'Esplora file: tasto destro → *Apri nel terminale*).
4. Se è la prima volta che usi script PowerShell, consenti l'esecuzione per questa finestra:
   ```powershell
   Set-ExecutionPolicy -Scope Process Bypass
   ```
5. Installa il pacchetto ESP32 e le librerie (circa 1,5 GB, ci vuole qualche minuto):
   ```powershell
   .\setup.ps1
   ```

### 2. Carica il firmware

1. Collega lo schermo al PC con il cavo USB-C.
2. **Chiudi l'Arduino IDE**, altrimenti potrebbe tenere occupata la porta.
3. Lancia:
   ```powershell
   .\build.ps1 -Upload
   ```
   La porta viene trovata da sola. Se non la trova, indicala tu, ad esempio `.\build.ps1 -Upload -Port COM5`
   (la vedi in *Gestione dispositivi → Porte*: è un "USB-SERIAL CH343").
4. Alla fine compare `Hard resetting via RTS pin...` e lo schermo si riavvia.

### 3. Configura dal telefono

Al primo avvio compare l'occhio con **"Benvenuto in Iris"** e poi un **QR code**.

> **Lingua.** In cima alla pagina di configurazione c'è **Italiano / English**: la scelta vale subito
> per la pagina e per lo schermo. Si può cambiare quando vuoi da *Impostazioni → Lingua*.

1. **QR 1 · Wi-Fi Iris**: inquadralo con la fotocamera del telefono e conferma: ti collega
   all'hotspot **Iris** (in alternativa collegati a mano con la password scritta sotto il QR).
2. **QR 2 · Apri la pagina**: appena il telefono è collegato, lo schermo mostra da solo il
   secondo QR. Inquadralo: la pagina **http://192.168.4.1** si apre in Safari (o Chrome).
   Toccando lo schermo passi da un QR all'altro.

   > Il telefono non apre la finestra automatica "Accedi alla rete", e va bene così:
   > su iPhone quella finestra si chiude appena cambi app e fa perdere tutto. In Safari invece
   > puoi uscire (per esempio per leggere il codice nell'email) e rientrare: i campi restano
   > compilati e l'hotspot resta acceso finché la configurazione non è finita.
   > Android potrebbe dire "Nessuna connessione a Internet": rispondi di **restare collegato**.
3. Nella pagina c'è già selezionata la **rete Wi-Fi più forte**: se non è la tua, tocca *Cambia*.
4. Scrivi la **password del Wi-Fi**, poi **email e password** dell'account Bambu Lab
   (quello dell'app Bambu Handy).
5. Premi **Collega**.
   - Se Bambu ti manda un **codice via email**, nella pagina compare un campo: inseriscilo e
     premi *Conferma codice*.
   - Se l'account ha più stampanti, tocca quella da seguire. Con una sola stampante non serve.
   - Se il tuo account usa un'**app di autenticazione** (verifica a due fattori), segui la
     sezione [Accesso con token](#accesso-con-token-account-con-app-di-autenticazione) più sotto.

Sullo schermo compare **"Collegato"** e poi l'orologio.

La pagina ricorda quello che hai scritto: se la chiudi, riaprendo **http://192.168.4.1**
ritrovi tutto. Il telefono si ricollega da solo all'hotspot Iris perché la sua password non
cambia (è diversa per ogni schermo ed è stampata sotto il QR).

> La password dell'account resta salvata solo nella memoria dello schermo e serve a rinnovare
> l'accesso in automatico (il token Bambu scade dopo circa 3 mesi). Le comunicazioni con Bambu
> sono cifrate e i certificati vengono verificati.

### Accesso con token (account con app di autenticazione)

Bambu protegge il passaggio della verifica con app (Google Authenticator e simili) con un
controllo anti-bot che accetta solo i browser veri, quindi Iris non può completarlo da solo.
In questo caso si copia il "token" dell'account da un browser e lo si incolla nella pagina di
configurazione.

1. Su un **computer** apri **https://bambulab.com** (per account cinesi: bambulab.cn) e
   accedi con il tuo account, completando la verifica con l'app.
2. Premi **F12** per aprire gli strumenti per sviluppatori del browser.
3. Apri i cookie del sito:
   - **Chrome / Edge**: scheda **Application** → a sinistra **Cookies** → **https://bambulab.com**
   - **Firefox**: scheda **Archiviazione** → **Cookie** → **https://bambulab.com**
4. Nella tabella cerca la riga con nome **`token`** e copia tutto il **valore**
   (una stringa molto lunga: fai doppio clic sul valore, poi Ctrl+C).
5. Fai arrivare il testo al telefono, per esempio con una nota o un'email a te stesso.
6. Nella pagina di configurazione di Iris apri **Altre opzioni** in fondo, incolla il token
   nel campo apposito e premi **Collega**. Email e password Bambu in questo caso non servono:
   puoi scrivere solo l'email come promemoria. Iris verifica subito il token con Bambu.

Il token dura circa **3 mesi**. Quando scade, lo schermo lo segnala in *Impostazioni* e
riapre da solo l'hotspot di configurazione: basta ripetere questi passi.
Il token dà accesso al tuo account: non condividerlo.

---

## Uso

Si passa da una schermata all'altra **scorrendo col dito** a destra e a sinistra.

| Schermata | Cosa mostra |
|---|---|
| **Orologio** | Data, ora, temperatura e umidità della stanza, bobina attiva (es. "PLA · 742 g"). Il cerchio esterno gira coi secondi, quello interno ha il colore della bobina ed è pieno in proporzione ai grammi rispetto alla capacità della bobina (399 g su 1000 g = 40%). |
| **Stampa** | Compare da sola quando parte una stampa: nome file, percentuale, tempo rimasto, strato, temperature di ugello e piatto, blocco a strati del colore del filamento. |
| **Filamento** | **Senza AMS**: la bobina vista dall'alto con i grammi al centro. **Con AMS**: le 4 bobine A1-A4, quella in uso ha il bordo bianco e la freccetta, i grammi sono rossi sotto i 200 g. Cambia da sola se l'AMS viene collegato o tolto. |
| **Archivio** | Le bobine tolte con i grammi rimasti. Tocca una voce per eliminarla. |
| **Impostazioni** | Stato di Wi-Fi, stampante, cloud e sensore, luminosità, **Lingua** (Italiano / English, vale subito senza riavvio), *Aggiorna* e *Info* (versione, iris.local, rete Wi-Fi, IP, canale del widget e in fondo *Ripristino di fabbrica*). Tocca *Wi-Fi* per i dettagli e per *Configura* dal telefono. |

**Bobina nuova.** Tipo e colore li legge dalla stampante: quelli che imposti nell'app o sulla
stampante per la bobina esterna o per lo slot AMS. Quando cambiano, lo schermo chiede
*"Bobina nuova?"* con due valori separati:

- **capacità della bobina** (la pastiglia in alto, es. *"PETG · bobina da 1000 g"*): toccala per
  passare a 250, 500, 750, 1000, 2000, 3000 g. Serve per disegnare gli anelli e le colonne AMS;
- **grammi rimasti** (tra i tasti − e +, tieni premuto per andare veloce): per una bobina nuova
  sono uguali alla capacità e la seguono quando la cambi; per una bobina già usata abbassali.

**Sì** salva, **Annulla** lascia la bobina come sconosciuta. Le bobine registrate prima di
questa versione sono state convertite da sole: capacità 1000 g (o la misura standard
successiva, se avevano più grammi).

**Archivio.** La bobina tolta viene salvata con i grammi rimasti. Se rimetti una bobina
con lo stesso tipo e colore, lo schermo chiede *"PLA Rosso 400 g, è questa?"*. Se ce ne sono
più di una uguale, mostra l'elenco.

**Conteggio.** All'avvio di una stampa Iris legge dalla cronologia cloud il peso stimato
del file, separato per slot AMS, e lo scala man mano che la percentuale avanza. Se la
stampa viene interrotta, scala solo la parte stampata. Se lo schermo si riavvia durante una
stampa non conta due volte.

**Correggere i grammi.** Nella schermata Filamento tocca la bobina (o la colonna dello slot AMS):
si apre la stessa finestra, dove puoi cambiare sia i grammi sia la capacità.

**Fine stampa.** Compare *Completata!* (o *Interrotta*) con i grammi usati; dopo 60 secondi,
o toccando lo schermo, si torna all'orologio. Anche se la stampante resta accesa con lo stato
"finito", la schermata Stampa non si riapre finché non parte una nuova stampa.

**Pagina web.** Con il telefono o il PC sulla stessa rete Wi-Fi apri **http://iris.local**:
mostra stampa, bobine e sensore e si aggiorna da sola. Se il nome non funziona (alcuni
Android vecchi non lo supportano), usa l'indirizzo IP che trovi in *Impostazioni → Wi-Fi*.

**Rifare la configurazione.** *Impostazioni → Wi-Fi → Configura* riapre l'hotspot senza perdere
nulla. Se il Wi-Fi salvato non risponde per 40 secondi, l'hotspot si apre da solo.

**Ripristino di fabbrica.** *Impostazioni → Info → Ripristino di fabbrica*: tienilo premuto
3 secondi (l'anello si riempie), poi conferma con **Sì** a *"Vuoi davvero ripristinare Iris?"*.
Se non tocchi niente per 10 secondi si annulla da solo. Cancella Wi-Fi, account e stampante
e riporta la lingua alla scelta iniziale (italiano, finché non la scegli di nuovo nella pagina
di configurazione); il widget iPhone torna spento, con un canale nuovo. Grammi e archivio restano.

**A prova di blocco.**
- *Ripristino di emergenza:* accendi lo schermo tenendo il dito appoggiato; dopo 5 secondi
  compare *"Ripristino…"* e Iris torna alla configurazione iniziale.
- Se Iris si blocca o si riavvia **3 volte di fila** prima di arrivare all'orologio, cancella
  la configurazione e riparte dalla configurazione dal telefono.
- Se la configurazione salvata è rovinata o incompleta, va direttamente alla configurazione.
- Un watchdog riavvia Iris se l'interfaccia resta ferma per 10 secondi o la rete per 3 minuti.
- La configurazione è salvata in due copie: la nuova viene scritta prima di cancellare la
  vecchia, quindi staccare la corrente durante un salvataggio non rovina niente.
- Wi-Fi, cloud e sensore hanno tutti un tempo massimo: senza sensore l'orologio mostra `--`.

---

## Widget iPhone (ntfy.sh)

Iris può mandare il suo stato a **ntfy.sh**, un servizio gratuito che non richiede un account. Un
widget sul telefono (per esempio con l'app Scriptable) può leggerlo anche fuori casa.
**Di default è spento**: finché non lo accendi Iris non manda niente.

1. **Accendilo** da *Impostazioni → Info*, toccando la riga **Widget**, oppure dalla scheda
   *Widget iPhone* di **http://iris.local**.
2. **Copia il canale**: `iris-` seguito da 20 caratteri casuali. Nella pagina *Widget* dello schermo
   c'è un **QR** che contiene solo il nome: inquadralo con la fotocamera del telefono e copia il testo.
   Da iris.local si seleziona con un tocco.
3. **Controlla** che arrivi qualcosa:
   ```
   curl "https://ntfy.sh/<canale>/json?poll=1&since=latest"
   ```
   Il JSON di Iris è nel campo `message` della risposta.

**Quando invia.** Appena lo accendi; pochi secondi dopo che una stampa inizia, finisce o cambia la
bobina; ogni 5 minuti durante la stampa o se qualcosa è cambiato; ogni 10 minuti a riposo. ntfy.sh
gratuito accetta 250 messaggi al giorno: se si supera il limite (per esempio stampando 24 ore di
fila) Iris aspetta e riprova. Se l'invio non riesce riprova al giro successivo, senza bloccare niente.

**Cosa invia** (meno di 2 KB; i valori sono un esempio):

```json
{"v":"1.2.1","t":1797618055,"ams":false,"active":"ext",
 "spools":[{"slot":"ext","type":"PLA","color":"#FFFFFF","name":"bianco","grams":742}],
 "print":{"state":"printing","name":"vaso.3mf","pct":45,"left_min":83,"layer":90,"layers":200,"nozzle":220,"bed":65},
 "room":{"temp":21.4,"hum":48},
 "last":{"name":"gancio.3mf","grams":23.4,"end":1797610200,"ok":true},
 "archive_n":1,"archive":[{"type":"PETG","color":"#000000","name":"nero","grams":310}]}
```

| Campo | Significato |
|---|---|
| `v`, `t` | versione del firmware, ora Unix dell'invio |
| `ams`, `active` | AMS collegato; slot attivo (`A1`-`A4`, `ext` = bobina esterna, `null` = nessuno) |
| `spools` | bobine presenti; `grams` è `null` se non li hai ancora impostati |
| `print.state` | `idle`, `printing`, `paused`, `finished`, `error` |
| `room` | sensore della stanza, `null` se non c'è |
| `last` | ultima stampa finita: nome, grammi usati (`null` se il peso non è noto), `end` = ora Unix di fine (`null` se è finita mentre Iris era spenta), `ok` = `false` se interrotta. `null` finché non ne finisce una |
| `archive`, `archive_n` | bobine in archivio, dalla più recente; `archive_n` è il totale. Con un archivio lungo la lista si ferma alle più recenti, per restare sotto i 2 KB |

Non contiene password, account, numeri di serie, nome del Wi-Fi o indirizzi IP. I canali ntfy.sh
però sono pubblici: **chi conosce il nome del canale può leggere questi dati**, compresi i nomi dei
file stampati, quindi non pubblicarlo. Il *Ripristino di fabbrica* ne crea uno nuovo.

---

## Aggiornare il firmware (pulsante Aggiorna)

*Impostazioni → Aggiorna*: Iris guarda l'ultima release del repository GitHub
**menorc94/iris-firmware** (`CFG_OTA_REPO` in `iris\config.h`).

- Se la versione è uguale o più vecchia di quella installata: *"Ultima versione già installata"*.
- Se è più nuova: *"Aggiornamento alla versione X…"* con la barra in percentuale, poi
  *"Fatto, riavvio…"* e lo schermo si riavvia con il firmware nuovo. Wi-Fi, account, grammi e
  archivio restano.
- Se manca il Wi-Fi o il download si interrompe: *"Aggiornamento non riuscito"*. Il firmware
  attuale non viene toccato.
- **Versioni fino alla 1.2.1:** il controllo può fallire con *"Aggiornamento non riuscito"* anche se è tutto a
  posto (errore corretto dalla 1.2.2). Riprova più volte, anche dopo aver spento e riacceso Iris. Se
  non basta c'è il web flasher, che però cancella anche Wi-Fi, grammi e archivio.

Come funziona: la memoria ha due spazi per il firmware (app0 e app1). Il nuovo viene scritto in
quello libero e diventa attivo solo se il file è arrivato intero e corretto. Al primo avvio il
firmware nuovo si conferma da solo dopo 30 secondi di funzionamento con il Wi-Fi collegato. Se
prima di allora si blocca o si riavvia, **torna in automatico alla versione precedente**.
I download usano HTTPS con i certificati inclusi nel firmware.

---

## Pubblicare un aggiornamento

Il repository deve restare **pubblico**: gli schermi scaricano senza password.

### A mano (niente da installare oltre a quello che c'è già)

1. In `iris\config.h` cambia `FW_VERSION`, ad esempio da `"1.0.0"` a `"1.0.1"`
   (numeri sempre crescenti, formato *maggiore.minore.correzione*).
2. In PowerShell, nella cartella del progetto:
   ```powershell
   .\tools\release.ps1
   ```
   Compila e prepara in `release\v1.0.1\` i file `iris.bin` (per il pulsante Aggiorna) e
   i file del web flasher (`iris-bootloader.bin`, `iris-partitions.bin`,
   `iris-boot_app0.bin`, `manifest.json`).
3. Apri <https://github.com/menorc94/iris-firmware/releases/new>:
   - *Choose a tag*: scrivi `v1.0.1` → *Create new tag*;
   - titolo `Iris v1.0.1`, due righe su cosa cambia;
   - trascina nel riquadro dei file **tutti i file** di `release\v1.0.1\` (per l'OTA basta
     `iris.bin`, gli altri servono al web flasher);
   - *Publish release*.
4. Da quel momento ogni schermo trova la versione nuova premendo *Aggiorna*.

Se installi **GitHub CLI** (`winget install GitHub.cli`, poi `gh auth login`), lo script
crea anche la release da solo e il passo 3 non serve.

### Automatico con GitHub Actions (facoltativo)

Il file `.github\workflows\release.yml` fa tutto da solo su GitHub: compila e crea la release
con i file; poi `pages.yml` aggiorna il web flasher. Il codice è già nel repository; per ogni
versione:

1. cambia `FW_VERSION`, fai commit e push;
2. crea e carica il tag uguale alla versione: `git tag v1.0.1` e `git push origin v1.0.1`.

Se il tag non è uguale a `FW_VERSION` l'Action si ferma, così non si pubblica una versione sbagliata.

---

## Prima installazione dal browser (web flasher)

**Pagina: https://menorc94.github.io/iris-firmware/** (italiano e inglese, si sceglie in alto).
Niente Arduino né programmi da installare: serve solo **Chrome o Edge sul computer**.

1. Apri la pagina con Chrome o Edge.
2. Collega la scheda con un **cavo USB-C dati**.
3. Premi **Installa Iris**, scegli la porta (*USB Serial* / *CH343*) e conferma.

La pagina installa sempre l'**ultima release** pubblicata e, prima di installare,
**cancella tutta la scheda** (anche Wi-Fi, account, grammi e archivio): così si sistemano
anche le schede bloccate. Alla fine lo schermo mostra *"Benvenuto in Iris"* e si configura
dal telefono; da lì in poi si aggiorna col pulsante *Aggiorna*.

**Il computer non vede la scheda?** Tieni premuto **BOOT**, premi e rilascia **RESET**, poi
lascia **BOOT**: la scheda entra in modalità di caricamento. Premi di nuovo *Installa Iris* e,
alla fine, **RESET** una volta. Se ancora non va: altro cavo / altra presa USB, oppure il driver
CH343 di WCH.

**Come funziona:** docs\index.html usa **ESP Web Tools**; il workflow
.github\workflows\pages.yml la pubblica su GitHub Pages insieme ai file dell'ultima release
(manifest.json, iris.bin, bootloader, partizioni, boot_app0), da solo a ogni release
pubblicata (o a mano da *Actions → Pages → Run workflow*). Nel manifest.json

ew_install_prompt_erase è **false**: così ESP Web Tools cancella sempre tutto senza chiedere.

---
## Sensore AHT20 + BMP280 (facoltativo)

Finché non è collegato, l'orologio mostra `-- °C · -- %`. Iris lo cerca ogni 10 secondi,
quindi basta collegarlo (meglio a schermo spento) senza ricaricare il firmware.

Collegamento verificato: **SDA = GPIO 15, SCL = GPIO 16**, alimentazione **3,3 V** (AHT20 su
0x38, BMP280 su 0x77). Sono `CFG_SENSOR_SDA` e `CFG_SENSOR_SCL` in `iris\config.h`.

### Cavo a 12 fili della scheda (connettore P2)

Fili contati partendo dal **grigio = n. 1**. Il piedino 1 del connettore è dal lato opposto,
quindi il filo n corrisponde al piedino 13 − n dello schema Waveshare.

| Filo | Colore | Piedino P2 | Segnale | Sensore |
|---|---|---|---|---|
| 1 | grigio | 12 | GPIO 33 | — |
| 2 | viola | 11 | GPIO 21 | — |
| 3 | | 10 | GPIO 18 | — |
| 4 | | 9 | GPIO 17 | — |
| 5 | arancione | 8 | GPIO 16 | **SCL** |
| 6 | marrone | 7 | GPIO 15 | **SDA** |
| 7 | rosso | 6 | 3V3 | **VDD / VIN** |
| 8 | nero | 5 | GND | **GND** |
| 9 | | 4 | BOOT (GPIO 0) | — |
| 10 | | 3 | RUN (reset) | — |
| 11 | rosso | 2 | **VSYS 5 V** | ⚠️ **mai collegare**: 5 V brucia il sensore |
| 12 | nero | 1 | GND | — |

---

## Opzioni tecniche (`iris\config.h`)

Di solito non servono, ma si possono cambiare: nome dell'hotspot, fuso orario, peso proposto
per le bobine nuove, soglia dei grammi in rosso, luminosità iniziale, pin del sensore.

`CFG_BAMBU_PUSHALL` è a `0`: Iris non invia **nessun** messaggio alla stampante e aspetta
gli aggiornamenti che manda lei, quindi dopo l'accensione alcune informazioni possono comparire
solo al primo cambiamento. Con `1`, alla connessione chiede alla stampante lo stato completo:
è una richiesta di sola lettura e non cambia nulla sulla stampante.

---

## Struttura del progetto

```
iris\            firmware (sketch Arduino)
  iris.ino       avvio
  config.h       opzioni tecniche
  net.cpp        Wi-Fi, ora, hotspot, cloud
  portal*.{h,cpp} hotspot + pagina di configurazione
  bambu_*.cpp    API cloud e MQTT Bambu Lab (sola lettura)
  model.cpp      stato condiviso, conteggio grammi, cambio bobina
  archive.cpp    archivio bobine (memoria permanente NVS)
  sensor.cpp     AHT20 + BMP280
  webstatus.cpp  pagina di stato http://iris.local
  widget.cpp     stato inviato a ntfy.sh per il widget iPhone (spento di default)
  ota.cpp        aggiornamento dal pulsante Aggiorna (release GitHub)
  safety.cpp     watchdog, contatore avvii, ripristino di emergenza
  ui_*.cpp       schermate LVGL
  i18n_strings.h TUTTE le scritte (schermo e pagine web) in italiano e inglese
  i18n.cpp       lingua attuale, T(...), /i18n.js per le pagine web
  lcd_gc9a01.cpp driver dello schermo
  font_*.c       font con le lettere accentate (generati)
  certs.h        certificati dei server Bambu (generati)
lv_conf.h        configurazione LVGL
build.ps1        compila / carica
setup.ps1        installa pacchetto ESP32 e librerie
tools\           rigenerazione di font e certificati, screenshot.ps1, release.ps1 (nuova versione)
docs\            pagina del web flasher (GitHub Pages)
.github\         Action che pubblica le release da sola
```

Versioni provate: pacchetto esp32 **4.0.0**, LVGL **9.6.0**, PubSubClient **2.8**, ArduinoJson **7.4.3**.
La libreria Arduino_GFX non è usata perché non compila col pacchetto esp32 4.0.0.

**Monitor seriale** (per vedere cosa succede): `.\build.ps1 -Monitor`
