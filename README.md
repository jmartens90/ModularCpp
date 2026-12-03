# Modular Synth

Een modulaire synthesizer als app (desktop, tablet en telefoon), gebouwd met C++ en Qt 6.
Je plaatst modules (oscillator, filter, envelope, ...) in een rack, verbindt ze met kabels,
speelt ze met een MIDI-keyboard en leert de basis met een ingebouwde tutorial.

Gebaseerd op de web-synth van [jmartens90/website](https://github.com/jmartens90/website).

## Status

| Stap | Inhoud | Klaar |
|---|---|---|
| 1 | Project, build-handleiding, UML | ✔ |
| 3a | OOP-kern: Module, Rack, kabels, basismodules (vereisten 1–10) | ✔ |
| 2 | Audiomotor: één oscillator naar de speaker | ✔ |
| 3 | Moduleraamwerk + basismodules | ✔ |
| 4 | Rack-scherm: modules, knoppen, kabels | ✔ |
| 5 | MIDI-keyboard | ✔ |
| 6 | Patches opslaan en laden | ✔ |
| 7 | Tutorial en klavier op het scherm | ✔ |
| 8 | Android-build, test op tablet | |
| 9 | Unit tests, bug ticket, vereisten aanduiden | |

## Bediening

- **Module toevoegen:** tik op een knop in de lade onderaan; de module komt op de eerste vrije plaats.
- **Module verplaatsen / verwijderen:** sleep aan de gekleurde titel / tik op ×.
- **Knop draaien:** sleep omhoog of omlaag, of gebruik het muiswiel. *run* is een aan/uit-drukknop.
- **Kabel leggen:** sleep van een jack naar een andere (een uitgang naar een ingang).
- **Kabel weghalen:** tik op de ingang (die kabel) of op de uitgang (al zijn kabels).
- **MIDI-keyboard:** plug het in (ook terwijl de app draait); het eerste toestel wordt meteen gebruikt, bovenaan kies je een ander.
  Zet een *midi in*-module in het rack en patch `cv` → vco `v/oct` en `gate` → env `gate`.
  Geen keyboard? Speel met de toetsen **a w s e d f t g y h u j k** (a = middelste C).
- **Tutorial:** tik bovenaan op *tutorial*. Zes korte hoofdstukken (oscillator, eerste stem, filter, extra, zelf spelen,
  diploma), elke stap één idee met een opdracht die de app zelf nakijkt. Wat je moet aanraken licht geel op; bij een
  puzzel helpt het lampje (*hint*). Je eigen rack wordt opzijgezet en komt terug als je stopt. De lessen staan in
  `tutorial/lessons.json`.
- **Klavier op het scherm:** knop *klavier* bovenaan (twee octaven, − en + om te verschuiven; met meerdere vingers
  tegelijk op een tablet). Werkt zoals een MIDI-keyboard: patch een *midi in*-module.
- **Patches:** tik bovenaan op *patches*. Daar sla je het rack op onder een naam (*mijn patches*) en laad je een
  eigen patch of een van de **voorbeelden** die bij de app horen (melodie, speelbaar met PSoC/MIDI, toevalsmelodie,
  wind, drone, melodie met bas). *nieuw* maakt het rack leeg. Eigen patches staan in de datamap van de app
  (Windows: `%APPDATA%\ModularSynth\patches`); de voorbeelden zitten in de map `patches/` van de broncode.
- **PSoC 6-controller** (map `firmware/psoc6-midi-controller`): plug het bord in met de USB-kabel van de KitProg.
  De app vindt de COM-poort zelf (bovenaan verschijnt in het groen `psoc: COM5` of zo) en leest de MIDI rechtstreeks,
  zonder extra programma's. Laad het voorbeeld *Speelbaar (PSoC / MIDI)* of patch zelf een *midi in*-module zoals hierboven. Sluit programma's die de poort
  gebruiken (seriële monitor, Hairless MIDI) eerst af.
- **Kabel verplaatsen:** sleep hem uit zijn ingang naar een andere ingang; laat je los in het niets, dan is hij weg.

## Bouwen vanaf een lege pc

### 1. Installeer Qt
1. Download de **Qt Online Installer** op <https://www.qt.io/download-qt-installer-oss> en maak (gratis) een Qt-account.
2. Kies **Custom installation** en vink aan:
   - **Qt 6.8 (LTS)** (of nieuwer, minstens 6.5), met daarin:
     - de compiler voor jouw systeem: *MinGW 64-bit* (Windows), *macOS* of *Desktop gcc 64-bit* (Linux)
     - **Qt Multimedia** (onder *Additional Libraries*)
     - **Qt Serial Port** (onder *Additional Libraries*), voor de PSoC 6-controller. Zonder bouwt de app ook,
       maar dan zonder de controller (bij CMake staat dan *Qt Serial Port niet gevonden*).
   - onder *Developer and Designer Tools*: **Qt Creator**, **CMake** en **Ninja**
     (op Windows ook dezelfde **MinGW**-versie als hierboven).
3. Alleen Linux: installeer nog een compiler, OpenGL- en ALSA-headers (voor MIDI), bv. op Ubuntu
   `sudo apt install build-essential libgl1-mesa-dev libasound2-dev`.

De MIDI-bibliotheek RtMidi zit al in de map `thirdparty/`; daarvoor hoef je niets te installeren.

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

## UML-diagram

Vereiste 1: 1. UML diagram of the entire planned project

Alle klassen hieronder bestaan al. Alles zit in de namespace `synth`.

```mermaid
classDiagram
    direction TB

    class Module {
        <<abstract>>
        -QString m_id
        -float m_sampleRate
        -int m_blockSize
        -vector~Port~ m_inputs
        -vector~Port~ m_outputs
        -vector~Param~ m_params
        +process(int frames)* void
        +typeName()* QString
        +reset() void
        +input(QString id) Port*
        +output(QString id) Port*
        +param(QString id) Param*
        #addInput(QString id) Port*
        #addOutput(QString id) Port*
        #addParam(QString id, float min, float max, float def) Param*
    }
    class Param {
        -QString m_id
        -float m_min
        -float m_max
        -float m_default
        -float m_value
        +value() float
        +setValue(float v) void
        +reset() void
    }
    class Port {
        -QString m_id
        -Direction m_direction
        -vector~float~ m_buffer
        -bool m_connected
        +data() float*
        +clear() void
        +add(Port source) void
    }
    class Cable {
        +Module* fromModule
        +Port* from
        +Module* toModule
        +Port* to
    }
    class Rack {
        -vector~Module~ m_modules
        -vector~Cable~ m_cables
        -vector~Output~ m_outputs
        +addModule(unique_ptr~Module~ m) Module*
        +removeModule(Module* m) void
        +connect(Module* from, QString out, Module* to, QString in) bool
        +disconnect(Module* to, QString in) void
        +process(float* out, int frames) void
        +reset() void
    }
    class Oscillator {
        -float m_phase
        +process(int frames) void
        +typeName() QString
        +reset() void
        +baseFrequency() float
        #shape(float phase) float
    }
    class Vco {
        -Param* m_wave
        #shape(float phase) float
    }
    class Lfo {
        #shape(float phase) float
    }
    class Vcf {
        -float m_low
        -float m_band
        +process(int frames) void
        +reset() void
    }
    class Vca {
        +process(int frames) void
    }
    class Envelope {
        -float m_level
        +process(int frames) void
        +reset() void
    }
    class Output {
        -vector~float~ m_signal
        +process(int frames) void
        +signal() vector~float~
    }

    class MidiIn {
        -vector~uint8_t~ m_held
        -atomic~float~ m_noteCv
        +process(int frames) void
        +noteOn(uint8_t note, uint8_t velocity) void
        +noteOff(uint8_t note) void
        +controlChange(uint8_t cc, uint8_t value) void
    }
    class Sequencer {
        -uint8_t m_step
        +process(int frames) void
        +noteForKnob(float knob)$ float
    }
    class Clock {
        -uint8_t m_position
        +process(int frames) void
        +bpm() float
    }
    class Noise {
        +process(int frames) void
    }
    class Mixer {
        +process(int frames) void
    }
    class SampleHold {
        -float m_held
        +process(int frames) void
    }
    class Delay {
        -RingBuffer~float~ m_buffer
        +process(int frames) void
    }
    class RingBuffer~T~ {
        -T* m_data
        -size_t m_capacity
        +push(T value) void
        +ago(size_t age) T
    }
    class ModuleFactory {
        +create(QString type, QString id, float rate, int block)$ unique_ptr~Module~
        +types()$ QStringList
    }
    class AudioEngine {
        <<QIODevice>>
        -Rack& m_rack
        -QAudioFormat m_format
        -unique_ptr~QAudioSink~ m_sink
        +chooseFormat()$ QAudioFormat
        +start() slot
        +stop() slot
        +started() signal
        +errorOccurred(QString) signal
        #readData(char* data, qint64 len) qint64
    }
    class SynthController {
        <<QObject, QML_ELEMENT>>
        -unique_ptr~Rack~ m_rack
        -QThread m_audioThread
        -AudioEngine* m_engine
        +playing bool
        +rack RackModel*
        +newPatch() void
        +startAudio() signal
        +stopAudio() signal
    }
    class MidiDevice {
        <<QObject, RtMidi>>
        -unique_ptr~RtMidiIn~ m_input
        -QStringList m_ports
        +openPort(int index) void
        +noteOn(int note, int velocity) signal
        +noteOff(int note) signal
        +controlChange(int cc, int value) signal
        -handleMessage(vector~uchar~ msg) void
    }
    class SerialMidiDevice {
        <<QObject, QSerialPort>>
        -QSerialPort m_port
        -MidiParser m_parser
        +portName() QString
        +noteOn(int note, int velocity) signal
        +noteOff(int note) signal
        +controlChange(int cc, int value) signal
        -scan() void
        -readBytes() void
    }
    class MidiParser {
        -uint8 m_status
        -int m_count
        +feed(uint8 byte, Message out) bool
        +reset() void
    }
    class PatchFile {
        +save(QJsonObject patch, path file)$ void
        +load(path file)$ QJsonObject
    }
    class PatchLibrary {
        <<QObject>>
        -path m_folder
        -vector~Preset~ m_presets
        +presets QVariantList
        +userPatches QStringList
        +loadPreset(int index) bool
        +loadUserPatch(QString name) bool
        +saveUserPatch(QString name) bool
        +removeUserPatch(QString name) void
    }
    class PatchError {
        <<std::runtime_error>>
    }
    class RackModel {
        <<QAbstractListModel>>
        -Rack& m_rack
        -vector~Placement~ m_placements
        +addModule(QString type) QString
        +moveModule(QString id, int row, int pos) bool
        +removeModule(QString id) void
        +setKnob(QString id, QString param, double v) void
        +connectPorts(QString a, QString pa, QString b, QString pb) bool
        +disconnectInput(QString id, QString in) void
        +clear() void
        +toJson() QJsonObject
        +fromJson(QJsonObject patch) QMap
        +cablesChanged() signal
    }
    class Tutorial {
        <<QObject>>
        -vector~Chapter~ m_chapters
        -QMap~QString,QString~ m_ids
        -QJsonObject m_ownRack
        +start() void
        +next() void
        +showHint() void
        +stop() void
        -makeCheck(QJsonValue rule) function~bool()~
        +changed() signal
        +stepDone() signal
    }
    class Chapter {
        +QString name
        +QJsonObject patch
        +vector~Step~ steps
    }
    class Step {
        +QString title
        +QString task
        +QStringList hints
        +bool puzzle
        +function~bool()~ isDone
    }

    Module <|-- Oscillator
    Oscillator <|-- Vco
    Oscillator <|-- Lfo
    Module <|-- Vcf
    Module <|-- Vca
    Module <|-- Envelope
    Module <|-- Output
    Module <|-- Sequencer
    Module <|-- Clock
    Module <|-- Noise
    Module <|-- Mixer
    Module <|-- Delay
    Module <|-- MidiIn
    Module <|-- SampleHold
    Delay *-- RingBuffer

    Module *-- "0..*" Port
    Module *-- "0..*" Param
    Rack *-- "0..*" Module
    Rack *-- "0..*" Cable
    Cable --> "2" Port
    ModuleFactory ..> Module : maakt
    AudioEngine --> Rack : rekent uit
    SynthController *-- Rack
    SynthController *-- RackModel
    SynthController --> AudioEngine : audio-thread, signal/slot
    MidiDevice ..> MidiIn : noten via signal/slot
    SynthController *-- MidiDevice
    PatchFile ..> PatchError : gooit
    SynthController *-- PatchLibrary
    PatchLibrary ..> PatchFile : opslaan/laden
    PatchLibrary --> RackModel : toJson/fromJson
    RackModel ..> PatchError : gooit
    SerialMidiDevice *-- MidiParser
    SerialMidiDevice ..> MidiIn : noten via signal/slot
    SynthController *-- SerialMidiDevice
    RackModel --> Rack : toont in QML
    Tutorial *-- "1..*" Chapter
    Chapter *-- "1..*" Step
    Tutorial --> RackModel : zet hoofdstuk klaar, controleert kabels en knoppen
    SynthController *-- Tutorial
```

### Waar zit wat in de code
| Vereiste | Bestand |
|---|---|
| 2 abstraction, 6 composition, 8 abstract base class, 9 virtual function | `src/synth/Module.h` |
| 3 encapsulation | `src/synth/Param.h` |
| 4 inheritance | `src/synth/Vco.h` |
| 5 polymorphism | `src/synth/Rack.cpp` |
| 7 base class | `src/synth/Oscillator.h` |
| 50 threads, 52 signals/slots | `src/app/SynthController.cpp` |
| 51 eigen Qt-klasse | `src/app/SynthController.h` |
| 34 template, 41 new, 42 delete | `src/synth/RingBuffer.h` |
| 37 unsigned char | `src/synth/Clock.h`, `src/synth/Sequencer.h` |
| 49 lambda | `src/synth/ModuleFactory.cpp`, `src/app/Tutorial.cpp` (makeCheck) |
| 27 dynamische polymorfie | `src/app/SynthController.cpp` |
| 48 exceptions, 58 externe bibliotheek, 59 hardware | `src/app/MidiDevice.h`, `src/app/MidiDevice.cpp` |
| 47 file-I/O | `src/app/PatchFile.cpp` |
| 59 hardware (PSoC 6 via UART/COM-poort) | `src/app/SerialMidiDevice.h` |
