<p align="center">
  <img src="docs/icon.png" width="112" height="112" alt="Icona di TeleFiles">
</p>

<h1 align="center">TeleFiles</h1>

<p align="center">
  <strong>Telegram come archivio di file, da Windows.</strong><br>
  Carica, cerca e scarica i file delle tue chat, gruppi e canali. Senza limiti di dimensione.
</p>

<p align="center">
  <img alt="Versione" src="https://img.shields.io/badge/versione-0.2.1-005FB8">
  <img alt="Windows 10 e 11" src="https://img.shields.io/badge/Windows-10%20%7C%2011-0078D4">
  <img alt="C++17 e Win32" src="https://img.shields.io/badge/C%2B%2B17-Win32%20%2B%20Direct2D-555">
  <img alt="Licenza MIT" src="https://img.shields.io/badge/licenza-MIT-2EA44F">
</p>

<p align="center">
  <a href="#funzioni">Funzioni</a> ·
  <a href="#file-oltre-il-limite-di-telegram">File grandi</a> ·
  <a href="#primo-avvio">Primo avvio</a> ·
  <a href="#compilazione">Compilazione</a> ·
  <a href="#aiuto">Aiuto</a>
</p>

---

TeleFiles è un client Telegram che fa una cosa sola: **gestire file**. Niente messaggi, sticker o
notifiche. Apri una chat e vedi l'elenco dei suoi documenti, video, audio e foto, come in Esplora
file. Trascini dentro file o cartelle e partono gli upload. Scegli cosa scaricare e segui tutto dal
pannello dei trasferimenti.

Un unico `.exe` nativo, senza DLL, senza runtime da installare. Usa [TDLib](https://github.com/tdlib/td),
la libreria ufficiale di Telegram, e il tuo account: i file restano sul cloud di Telegram.

## Funzioni

| | |
|---|---|
| **Elenco file per chat** | Messaggi salvati, chat, gruppi e canali. Filtri per tipo, ricerca per nome, ordinamento per nome, dimensione o data. |
| **Upload di file e cartelle** | Trascina nella finestra o usa *Carica*. Le sottocartelle vengono ricreate al download. |
| **File di qualsiasi dimensione** | Oltre i 2 GB (4 GB con Premium) il file viene diviso e ricomposto da solo, con verifica SHA-256. |
| **Coda dei trasferimenti** | Fino a 5 in parallelo, pausa e ripresa anche dopo aver chiuso l'app, riavvio automatico se un trasferimento si blocca. |
| **Rispetta i limiti di Telegram** | Se Telegram chiede di aspettare, TeleFiles attende e riprende da solo. |
| **Canali e gruppi** | Crea canali o gruppi dove archiviare file, elimina file o canali interi. |
| **Accesso** | Codice QR o numero di telefono, con verifica in due passaggi. Profilo con stato Premium o gratuito. |
| **Portable** | La stessa app funziona da una chiavetta USB, con dati e impostazioni nella sua cartella. |
| **Stile Windows 11** | Tema chiaro, scuro o di sistema. Segoe UI Variable, angoli arrotondati, layout di snap. |

## File oltre il limite di Telegram

Telegram accetta file fino a **2000 MiB** (4000 MiB con Premium). Quando carichi qualcosa di più
grande:

1. TeleFiles divide il file in parti appena sotto il limite e le invia come documenti normali
   (`film.mkv.001`, `film.mkv.002`, …). Mentre una parte viene inviata, la successiva è già in
   preparazione.
2. Nella chat il file appare come **una sola riga**, con il numero di parti.
3. Al download TeleFiles scarica le parti, le unisce e controlla l'hash di ognuna e del file intero.
   Se una parte arriva corrotta la riscarica da sola.

Gli hash usano le istruzioni SHA della CPU quando ci sono (Intel recenti, AMD Ryzen): la velocità
di divisione e ricomposizione dipende dal disco, non dal processore.

Le parti sono una semplice divisione binaria: anche senza TeleFiles si ricompongono con 7-Zip
oppure con `copy /b film.mkv.001 + film.mkv.002 film.mkv`.

<details>
<summary>Formato della didascalia delle parti</summary>

```
film.mkv · parte 2 di 3
#tf7f3a2b9c01d4 p2/3 s5798205440
h<sha256 della parte>
H<sha256 del file intero>      (solo nell'ultima parte)
```

L'hashtag `#tf…` identifica il gruppo di parti: TeleFiles lo usa per ritrovarle tutte con una
ricerca nella chat. Se il file viene da una cartella caricata, una riga `📁 Cartella/Sottocartella`
indica dove ricrearlo.

</details>

## Primo avvio

Ogni client Telegram non ufficiale ha bisogno di credenziali API proprie. Sono gratuite e si
creano una volta sola:

1. Vai su <https://my.telegram.org>, poi *API development tools*, e crea un'applicazione.
2. Copia `api.ini.example` come `api.ini` accanto a `TeleFiles.exe` (oppure in
   `%APPDATA%\TeleFiles\`) e inserisci `api_id` e `api_hash`.
3. Avvia TeleFiles e accedi inquadrando il codice QR dal telefono
   (*Impostazioni → Dispositivi → Collega dispositivo*) oppure con il numero.

### Versione portable

Con il file `TeleFiles.portable` accanto all'exe, TeleFiles tiene **tutto nella sua cartella**
(sessione, impostazioni, coda, download) e non scrive nel registro. I percorsi sono salvati come
relativi, quindi funziona anche se la chiavetta cambia lettera. Togliendo il file, lo stesso exe
torna a usare `%LOCALAPPDATA%`.

> [!WARNING]
> La cartella `Data` (o `%LOCALAPPDATA%\TeleFiles`) contiene la sessione del tuo account:
> chi la copia può accedervi. Non condividerla. Per revocare l'accesso usa *Esci dall'account*
> oppure, dal telefono, *Impostazioni → Dispositivi*.

<details>
<summary>Dove salva i dati</summary>

| Cosa | Installata | Portable |
|---|---|---|
| Sessione e cache TDLib | `%LOCALAPPDATA%\TeleFiles\td`, `…\files` | `Data\td`, `Data\files` |
| Impostazioni e coda | `%LOCALAPPDATA%\TeleFiles\settings.json`, `queue.json` | `Data\settings.json`, `Data\queue.json` |
| Parti temporanee in upload | `%LOCALAPPDATA%\TeleFiles\upload-temp` | `Data\upload-temp` |
| Registro | `%LOCALAPPDATA%\TeleFiles\telefiles.log` | `Data\telefiles.log` |
| Download (predefinito) | `Download\TeleFiles` | `Download` accanto all'exe |
| Credenziali API | `api.ini` accanto all'exe o `%APPDATA%\TeleFiles\api.ini` | `api.ini` accanto all'exe |

</details>

## Compilazione

Serve Visual Studio 2022 o 2026 con il carico di lavoro C++ (include CMake e vcpkg). Poi basta un
doppio clic su `build.bat`, oppure:

```bat
set VCPKG_ROOT=C:\vcpkg
build.bat
```

`build.bat` trova da solo Visual Studio e vcpkg, compila la Release x64 statica e crea
`dist\TeleFiles-0.2.1-portable.zip`. Le dipendenze (TDLib, nlohmann/json) arrivano da vcpkg
con il triplet `x64-windows-static`. **La prima compilazione di TDLib dura 20-40 minuti**, le
successive usano la cache.

Opzioni CMake:

| Opzione | Effetto |
|---|---|
| `-DTELEFILES_PORTABLE=ON` | exe sempre portable, anche senza `TeleFiles.portable` |
| `-DTELEFILES_API_ID=… -DTELEFILES_API_HASH=…` | credenziali API incluse nell'exe, senza `api.ini` |

<details>
<summary>Struttura del codice</summary>

```
src/core/   logica portabile, senza Win32
  Engine      account, chat, elenco file, coda dei trasferimenti
  TdClient    involucro dell'interfaccia JSON di TDLib
  Split       divisione, didascalie e ricomposizione delle parti
  Sha256      SHA-256 (con SHA-NI quando la CPU le ha)
src/app/    interfaccia Win32 + Direct2D/DirectWrite
```

</details>

## Limiti noti

- Senza Premium Telegram può limitare la velocità di download: un client diverso non lo cambia.
- Ogni parte di un file diviso occupa un messaggio nella chat.
- In pausa, un upload riparte dalla parte in corso. Quanto della parte riprende dipende da TDLib.
- Durante l'upload di un file diviso servono circa 4 GB liberi per le parti temporanee
  (8 GB con Premium).

## Aiuto

- **Problemi o richieste**: apri una segnalazione su
  [github.com/Kyo89-sudo/TeleFiles/issues](https://github.com/Kyo89-sudo/TeleFiles/issues).
  Se un trasferimento si blocca o fallisce, allega `telefiles.log`: annota invii, parti,
  riavvii ed errori, ma non contiene messaggi né credenziali.
- **Novità di ogni versione**: [CHANGELOG.md](CHANGELOG.md).
- **Codice sorgente e aggiornamenti**: [github.com/Kyo89-sudo/TeleFiles](https://github.com/Kyo89-sudo/TeleFiles).
- **Altri progetti**: [github.com/Kyo89-sudo](https://github.com/Kyo89-sudo).

## Licenza

TeleFiles è distribuito con licenza [MIT](LICENSE). Usa [TDLib](https://github.com/tdlib/td)
(Boost Software License 1.0), [nlohmann/json](https://github.com/nlohmann/json) (MIT) e
[QR Code generator](https://github.com/nayuki/QR-Code-generator) di Nayuki (MIT).

TeleFiles non è un'app ufficiale di Telegram e non è affiliato a Telegram.
