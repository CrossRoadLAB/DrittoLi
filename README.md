<p align="center"><img src="drittoli/assets/icon.png" width="112" alt=""></p>
<h1 align="center">DrittoLi</h1>
<p align="center"><b>Don't throw away the old navigator. Give it a new job.</b><br>
<a href="#italiano">Italiano</a> · <a href="https://github.com/CrossRoadLAB/DrittoLi/releases/latest">Download</a></p>

![DrittoLi on the navigator](docs/navigatore.png)

## Why it exists

Many car navigators end up in a drawer or in the bin while their hardware still works. The screen, the GPS and the speaker are fine: what has aged is the software, with maps nobody updates any more.

DrittoLi was created to **avoid throwing away old technology and to put it back to use today**. It replaces the interface and the maps of a Windows CE navigator, so a device that had become useless can guide you again:

- **Current maps.** They come from OpenStreetMap and you can update them whenever you want.
- **Useful today.** Alternative routes, estimated tolls, restricted zones, speed limits, road signs, shops and addresses, voice, 9 languages.
- **No account, no subscription, no connection while driving.** Everything works offline.
- **Open source.** Anyone can study it, repair it or adapt it to another device.

## Which model it works on

| | |
|---|---|
| **Model** | **SkyWay NAVI-3545** (Art. Nr. A71.340) |
| Processor | MediaTek MT3351 |
| System | Windows CE 5.0 |
| Screen | 3.5″ touch, 320×240 |
| Needs | the SD card, and a computer to load the maps |

**This is the only model DrittoLi has been developed for and run on.** Navigators sold under other names can have similar hardware inside, but compatibility is not known. Other screen sizes are not supported.

**Status:** early version. The app runs on the real device; navigation has been tested mostly in simulation, so do not rely on it alone while driving.

Before trying it on another device, copy the whole SD card to your computer. Never install the firmware of a different model: it can stop the navigator from starting.

## How it is made

- **The navigator app** (`navigatore/`), written in C for Windows CE 5.0. It runs from the SD card and keeps the original program there, under another name.
- **The program for Windows and Mac** (`drittoli/`), which downloads the map of the area you choose, converts it and copies everything to the navigator.

![The program for Windows and Mac](docs/programma.png)

## Install

Download the file for your computer from [Releases](https://github.com/CrossRoadLAB/DrittoLi/releases/latest).

- **Windows 10 and 11:** open the `.exe`. It is not signed, so SmartScreen may show a warning: choose *More info*, then *Run anyway*.
- **macOS:** open the `.dmg` and drag DrittoLi to Applications. It is not notarised, so the first time go to *System Settings → Privacy & Security* and choose *Open Anyway*. Allow access to removable volumes.

Then:

1. Copy the whole content of the navigator's SD card to a folder on your computer, as a backup.
2. Connect the navigator, or put its SD card in a card reader.
3. Press **DOWNLOAD** on one or more areas, then **UPDATE DEVICE**. Neighbouring areas are linked: the navigator changes area by itself while you drive.
4. Optional: on the **ROUTES** page prepare your routes with the mouse and save them. You will find them on the navigator in DESTINATION > Saved routes.
5. Remove the disk safely and restart the navigator.

Tolls, limits and restrictions are only a guide: road signs always come first.

## Startup logo (optional)

On the NAVI-3545 the boot picture can be replaced too. Copy `drittoli/assets/LOGO.BMP` to the root of the SD card, then switch the device off and on **with the power connected**, and do not unplug it until the app starts. The picture must stay 320×240, 16 bit. The original picture cannot be restored unless you have a copy of it.

## Run from source

Needs Python 3.12 or newer.

```bash
pip install -r requirements.txt
python main.py
```

On Windows you can open `run_windows.bat`. `build_windows.bat` and `build_macos.command` build the app on your computer.

`python navigatore/build.py` builds the navigator app. It needs `clang`, `lld` and `llvm-nm`, and writes `MobileNavigator.exe`: copy it to `drittoli/assets/sd/MobileNavigator/`.

## Publish a release

1. Change `__version__` in `drittoli/__init__.py`.
2. Add a section with the same number to `CHANGELOG.md`.
3. Push to `main`: GitHub tests the program, builds it for Windows and Mac and publishes the release.

---

## Italiano

**Non buttare il vecchio navigatore. Dagli un nuovo lavoro.**

### Perché esiste

Tanti navigatori per auto finiscono in un cassetto o nella spazzatura quando l'hardware funziona ancora. Schermo, GPS e altoparlante vanno bene: a essere invecchiato è il software, con mappe che nessuno aggiorna più.

DrittoLi è nato per **evitare di buttare via vecchia tecnologia e rimetterla in uso oggi**. Sostituisce l'interfaccia e le mappe di un navigatore con Windows CE, così un apparecchio diventato inutile torna a guidarti:

- **Mappe attuali.** Arrivano da OpenStreetMap e le aggiorni quando vuoi.
- **Utile oggi.** Percorsi alternativi, pedaggi stimati, ZTL, limiti di velocità, cartelli, attività e indirizzi, voce, 9 lingue.
- **Niente account, abbonamenti o connessione mentre guidi.** Funziona tutto offline.
- **Open source.** Chiunque può studiarlo, ripararlo o adattarlo a un altro apparecchio.

### Su quale modello funziona

| | |
|---|---|
| **Modello** | **SkyWay NAVI-3545** (Art. Nr. A71.340) |
| Processore | MediaTek MT3351 |
| Sistema | Windows CE 5.0 |
| Schermo | touch da 3,5″, 320×240 |
| Serve | la scheda SD e un computer per caricare le mappe |

**È l'unico modello per cui DrittoLi è stato sviluppato e su cui è stato fatto girare.** Navigatori venduti con altri nomi possono avere un hardware simile, ma la compatibilità non è nota. Schermi di altre dimensioni non sono supportati.

**Stato:** versione iniziale. L'app gira sull'apparecchio vero; la navigazione è stata provata soprattutto in simulazione, quindi non affidarti solo a lei mentre guidi.

Prima di provarlo su un altro apparecchio copia tutta la scheda SD sul computer. Non installare mai il firmware di un modello diverso: può impedire al navigatore di accendersi.

### Com'è fatto

- **App per il navigatore** (`navigatore/`), scritta in C per Windows CE 5.0. Parte dalla scheda SD e conserva lì il programma originale, con un altro nome.
- **Programma per Windows e Mac** (`drittoli/`), che scarica la mappa della zona scelta, la converte e copia tutto sul navigatore.

### Installazione

Scarica il file per il tuo computer dalle [Release](https://github.com/CrossRoadLAB/DrittoLi/releases/latest).

- **Windows 10 e 11:** apri il file `.exe`. Non è firmato, quindi SmartScreen può mostrare un avviso: scegli *Ulteriori informazioni*, poi *Esegui comunque*.
- **macOS:** apri il file `.dmg` e trascina DrittoLi in Applicazioni. Non è autenticato da Apple: la prima volta vai in *Impostazioni di Sistema → Privacy e sicurezza* e scegli *Apri comunque*. Consenti l'accesso ai volumi rimovibili.

Poi:

1. Copia tutto il contenuto della scheda SD del navigatore in una cartella del computer, come backup.
2. Collega il navigatore, oppure metti la sua scheda SD in un lettore.
3. Premi **SCARICA** su una o più zone, poi **AGGIORNA NAVIGATORE**. Le zone vicine vengono collegate: il navigatore passa da una all'altra da solo mentre guidi.
4. Facoltativo: nella pagina **PERCORSI** prepara i percorsi con il mouse e salvali. Li trovi sul navigatore in DESTINAZIONE > Percorsi salvati.
5. Rimuovi il disco in sicurezza e riavvia il navigatore.

Pedaggi, limiti e divieti sono indicativi: valgono sempre i cartelli sulla strada.

### Logo di accensione (facoltativo)

Sul NAVI-3545 si può cambiare anche l'immagine di accensione. Copia `drittoli/assets/LOGO.BMP` nella scheda SD, fuori da ogni cartella, poi spegni e riaccendi **con l'alimentazione collegata** e non staccarla finché non parte l'app. L'immagine deve restare di 320×240 punti a 16 bit. Quella originale non si può rimettere se non ne hai una copia.

---

## License / Licenza

MIT, see [LICENSE](LICENSE). Credits and data sources in [THIRD_PARTY.md](THIRD_PARTY.md).
