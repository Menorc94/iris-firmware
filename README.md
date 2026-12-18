# Iris

**🇮🇹** Contafilamento per **Bambu Lab A1** su schermo rotondo **Waveshare ESP32-S3-Touch-LCD-1.28**.
Legge lo stato della stampante dal cloud Bambu (sola lettura, nessuna modalità LAN), mostra ora,
stampa in corso, bobine (esterna o AMS lite), temperatura e umidità, e tiene il conto dei grammi
rimasti su ogni bobina. In **italiano o inglese**.

- **Installazione:** web flasher su <https://menorc94.github.io/iris-firmware/>: Chrome o Edge sul
  computer, cavo USB-C, *Installa Iris*. Installa sempre l'ultima versione e cancella prima tutta
  la scheda. Se il PC non vede la scheda: tieni **BOOT**, premi e rilascia **RESET**, lascia **BOOT**.
- **Configurazione:** dal telefono al primo avvio; in cima alla pagina scegli **Italiano / English**
  (Wi-Fi e account Bambu non sono nel codice).
- **Lingua:** *Impostazioni → Lingua*, vale subito senza riavvio. Tutte le scritte sono in
  [`iris/i18n_strings.h`](iris/i18n_strings.h).
- **Aggiornamenti:** *Impostazioni → Aggiorna* scarica l'ultima [release](https://github.com/menorc94/iris-firmware/releases).
- **Widget iPhone** (facoltativo, spento di default): *Impostazioni → Info → Widget* o
  <http://iris.local>. Iris manda bobine, stampa e temperatura della stanza a un canale casuale di
  [ntfy.sh](https://ntfy.sh), senza account e senza dati privati.
- Guida completa (in italiano): [LEGGIMI.md](LEGGIMI.md).

---

**🇬🇧** Filament counter for the **Bambu Lab A1** on the round **Waveshare ESP32-S3-Touch-LCD-1.28**
display. It reads the printer status from the Bambu cloud (read-only, no LAN mode), shows the time,
the current print, the spools (external or AMS lite), room temperature and humidity, and keeps
track of the grams left on each spool. In **English or Italian**.

- **Install:** web flasher at <https://menorc94.github.io/iris-firmware/>: Chrome or Edge on a
  computer, USB-C cable, *Install Iris*. It always installs the latest version and fully erases the
  board first. If the computer doesn't see the board: hold **BOOT**, press and release **RESET**,
  release **BOOT**.
- **Setup:** from your phone on first boot; choose **Italiano / English** at the top of the page
  (Wi-Fi and Bambu account are not stored in the code).
- **Language:** *Settings → Language*, applied immediately without a restart. All texts live in
  [`iris/i18n_strings.h`](iris/i18n_strings.h).
- **Updates:** *Settings → Update* downloads the latest
  [release](https://github.com/menorc94/iris-firmware/releases).
- **iPhone widget** (optional, off by default): *Settings → Info → Widget* or <http://iris.local>.
  Iris sends spools, print and room temperature to a random [ntfy.sh](https://ntfy.sh) channel,
  with no account and no private data.
- Full guide (Italian): [LEGGIMI.md](LEGGIMI.md).

Build: Arduino core esp32 4.0.0, LVGL 9.6.0, ArduinoJson 7, PubSubClient · Font: Nunito (SIL OFL).
