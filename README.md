# Modular Synth

Een modulaire synthesizer als app (desktop, tablet en telefoon), gebouwd met C++ en Qt 6.
Je plaatst modules (oscillator, filter, envelope, ...) in een rack, verbindt ze met kabels,
speelt ze met een MIDI-keyboard en leert de basis met een ingebouwde tutorial.

Gebaseerd op de web-synth van [jmartens90/website](https://github.com/jmartens90/website).

## Status

| Stap | Inhoud | Klaar |
|---|---|---|
| 1 | Project, build-handleiding, UML | ✔ |
| 2 | Audiomotor: één oscillator naar de speaker | |
| 3 | Moduleraamwerk + basismodules | |
| 4 | Rack-scherm: modules, knoppen, kabels | |
| 5 | MIDI-keyboard | |
| 6 | Patches opslaan en laden | |
| 7 | Tutorial | |
| 8 | Android-build, test op tablet | |
| 9 | Unit tests, bug ticket, vereisten aanduiden | |

## Bouwen vanaf een lege pc

### 1. Installeer Qt
1. Download de **Qt Online Installer** op <https://www.qt.io/download-qt-installer-oss> en maak (gratis) een Qt-account.
2. Kies **Custom installation** en vink aan:
   - **Qt 6.8 (LTS)** (of nieuwer, minstens 6.5), met daarin:
     - de compiler voor jouw systeem: *MinGW 64-bit* (Windows), *macOS* of *Desktop gcc 64-bit* (Linux)
     - **Qt Multimedia** (onder *Additional Libraries*)
   - onder *Developer and Designer Tools*: **Qt Creator**, **CMake** en **Ninja**
     (op Windows ook dezelfde **MinGW**-versie als hierboven).
3. Alleen Linux: installeer nog een compiler en OpenGL-headers, bv. op Ubuntu
   `sudo apt install build-essential libgl1-mesa-dev`.

### 2. Haal de code
```
git clone https://github.com/jmartens90/ModularCpp.git
```
(of in GitHub: *Code → Download ZIP* en pak het uit)

### 3. Open en bouw in Qt Creator
1. Start Qt Creator → **File → Open File or Project** → kies `CMakeLists.txt` in de map `ModularCpp`.
2. Kies in het venster *Configure Project* de kit **Desktop Qt 6.x** en klik **Configure Project**.
3. Klik op de groene **Run**-knop (of `Ctrl+R`). Het venster *modular synth* verschijnt.

### Of via de terminal
```
cmake -S . -B build -DCMAKE_PREFIX_PATH=<pad-naar-Qt>/6.8.x/<compiler>
cmake --build build
./build/appModularSynth        # Windows: build\appModularSynth.exe
```

Android (stap 8) en MIDI (stap 5) krijgen hier later hun eigen uitleg.

## Ontwerp

Het UML-klassendiagram van het hele geplande project staat in [docs/uml.puml](docs/uml.puml)
(PlantUML; bekijk het op <https://www.plantuml.com/plantuml> of met de PlantUML-plugin in Qt Creator/VS Code).
