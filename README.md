# ⚡ DotNote

**Il tuo tool di produttività immediata, sempre a portata di tastiera.**  
DotNote è un'app minimalista in puro C++ che risiede silenziosamente nella System Tray. Non disturba il tuo workflow, ma è pronta ad apparire all'istante (tramite Global Hotkey) ogni volta che devi prendere un appunto al volo. Nessuna finestra pesante in background, zero distrazioni, solo pura velocità. 🚀

---

## 🎥 Demo in Azione

<!-- [INSERIRE QUI UNA GIF/VIDEO] -->
> **Tip per il video:** Mostra il workflow fluido. Tieni aperto il browser o il tuo IDE, premi la combinazione di tasti e fai apparire la nota in sovrimpressione! Scrivi qualcosa, premi l'ingranaggio per cambiare colore (o Hotkey) senza aprire pop-up e chiudila con la "X". Infine, riaprila per mostrare la persistenza dei dati. BAM! 💥

---

## ✨ Caratteristiche Principali (Key Features)

* **Integrazione System Tray:** Nessuna finestra ingombrante in background o sulla barra delle applicazioni. Il processo gira in modo totalmente silente.
* **Single Page Application (SPA) Desktop:** L'app utilizza un moderno sistema di "view switching" interno. L'area impostazioni e l'area note convivono nella stessa finestra senza fastidiosi pop-up.
* **Estetica Moderna & Dark Mode:** Una UI curatissima, con bordi arrotondati nativi (DWM API), barra del titolo personalizzata (Deep Black) e supporto Dark/Light mode integrato.
* **Global Hotkey Personalizzabile:** Definisci la tua combinazione di tasti preferita e richiama i tuoi appunti ovunque ti trovi, catturando i tasti a basso livello.
* **Onboarding Intelligente:** Al primo avvio, l'app ti accoglie e ti permette di scegliere con una finestra nativa dove salvare il file `notes.txt` (es. in una cartella Dropbox/Drive per il cloud sync immediato).
* **100% Portatile:** L'eseguibile risolve dinamicamente il proprio percorso, permettendoti di spostarlo ovunque nel tuo PC e continuare a funzionare perfettamente! 🎒

---

## 🛠️ Sfide Tecniche (Technical Challenges)

Sviluppare interfacce pulite in puro Win32 C++ è una vera sfida rispetto ai moderni framework, ma i vantaggi in termini di performance e leggerezza sono ineguagliabili. Ecco i problemi più complessi che ho risolto:

* **Gestione delle Win32 API per la Tray Icon e la Global Hotkey:**  
  A differenza degli eventi standard della tastiera che richiedono il *focus* della finestra, ho utilizzato `RegisterHotKey` per ascoltare la combinazione a livello di sistema operativo. Questo assicura che l'app reagisca istantaneamente. Inoltre, ho gestito accuratamente la pulizia della Tray Icon (`Shell_NotifyIcon`) nell'evento `WM_DESTROY` per evitare fastidiose "icone fantasma" al termine del processo.

* **Implementazione del 'View Switching' logico (Zero Librerie Esterne):**  
  Invece di affidarmi a pesanti framework grafici o creare finestre figlie, ho implementato un rendering SPA-like. Intercettando `WM_PAINT`, l'app "disegna a mano" l'interfaccia (bottoni arrotondati, icone) gestendo uno *state machine* interno (View Note vs View Settings), mantenendo il codice incredibilmente veloce ed efficiente.

* **Integrazione DWM e Common Dialogs:**  
  Per ottenere l'aspetto borderless mantenendo i bordi arrotondati di sistema (su Windows 11), ho manipolato `WM_NCCALCSIZE` e usato `DwmSetWindowAttribute`. Per l'esperienza utente al primo avvio, ho sfruttato `GetSaveFileNameA` della libreria `comdlg32`, riducendo al minimo la barriera all'ingresso senza gonfiare il peso dell'eseguibile.

---

## 💻 Come Usarlo (Build & Run)

Questo progetto utilizza esclusivamente librerie native di Windows.

### Compilazione tramite GCC / MinGW
Se usi GCC, apri il terminale nella cartella del progetto:
```bash
# 1. Compila il file di risorse (per iniettare l'icona)
windres resource.rc -O coff -o resource.res

# 2. Compila il codice linkando le API DWM e Common Dialogs
g++ main.cpp resource.res -o notes.exe -mwindows -ldwmapi -lcomdlg32 -static
```

### Compilazione tramite Visual Studio
1. Crea un progetto "Windows Desktop Application" C++.
2. Importa `main.cpp` e `resource.rc` (con la tua `icon.ico`).
3. Vai in **Proprietà del Progetto -> Linker -> Input -> Dipendenze Aggiuntive** e aggiungi `dwmapi.lib`.
4. Assicurati che **SubSystem** sia `Windows (/SUBSYSTEM:WINDOWS)`.
5. Compila!

---

## 🔮 Roadmap / Sviluppi Futuri

Non voglio fermarmi qui! Ho in mente un paio di feature per rendere questo tool ancora più potente:
- **Export in Markdown:** Possibilità di formattare il testo e salvarlo come file `.md` compatibile con GitHub. 📝
- **Cloud Sync:** Sincronizzazione automatica del file `notes.txt` su servizi cloud per condividere appunti tra più PC. ☁️
- **Snippet Rapidi:** Supporto per auto-completamento di piccoli frammenti di codice.

---
*Progetto sviluppato con passione per l'Hack Club Community!* ⚙️
