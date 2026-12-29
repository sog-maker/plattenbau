<p align="center">
  <img src="docs/img/banner.png" alt="PLATTENBAU" width="720">
</p>

<p align="center"><b>Eine Groovebox-Firmware für das M-VAVE FM-1: ein Hochhaus bei Nacht, das Boom Bap, Memphis und dunklen Soul spielt</b><br>
jede Etage ist eine Spur, jedes Fenster ein Schritt: Licht an heißt Ton an</p>

<p align="center">
  <a href="https://github.com/sog-maker/plattenbau/releases/latest"><img src="https://img.shields.io/github/v/release/sog-maker/plattenbau?label=release&color=c62d39" alt="Neueste Version"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MPL--2.0-blue.svg" alt="Lizenz: MPL-2.0"></a>
  <img src="https://img.shields.io/badge/hardware-M--VAVE%20FM--1-555" alt="Hardware: M-VAVE FM-1">
  <a href="https://sog-maker.github.io/plattenbau/"><img src="https://img.shields.io/badge/play-in%20the%20browser-ff5f8c" alt="Im Browser spielen"></a>
</p>

> **Stand:** PLATTENBAU ist neu (0.x). Das Programm lief auf einem echten FM-1, geprüft als Entwicklungsstand dieser Version: installiert von einer anderen Firmware und von der Original-V15 aus, und V15 wieder darüber. Probleme bitte [melden](https://github.com/sog-maker/plattenbau/issues).

<p align="center"><b>Erst ausprobieren:</b> <a href="https://sog-maker.github.io/plattenbau/">im Browser spielen</a><br>
<b>Neu bei PLATTENBAU?</b> Die <a href="#bedienung">Bedienung</a> lesen, den <a href="docs/cheatsheet/PLATTENBAU-Cheat-Sheet-DE.pdf">Spickzettel</a> (<a href="docs/cheatsheet/PLATTENBAU-Cheat-Sheet.pdf">English</a>) neben das Gerät legen und der <a href="INSTALL.de.md">Installation</a> folgen.</p>

<p align="center"><img src="docs/img/screens.png" alt="Die sechs Häuser, die Seite FX und ein Regler" width="720"></p>

PLATTENBAU ist ein Hochhaus bei Nacht. Seine sechs Etagen sind sechs Spuren, die sechzehn Fenster einer Etage die sechzehn Schritte eines Takts. Sechs Häuser sind sechs geschriebene Songs, die nacheinander von selbst spielen, während man Lichter schaltet, Noten spielt und die Effekte zieht. Alle Klänge sind berechnet, es gibt keine Samples. Die Texte auf dem Gerät sind englisch.

PLATTENBAU ist freie Software. Sie baut auf [fm1-base](https://github.com/charlesvestal/fm1-base) auf, der Plattform für FM-1-Firmwares, und ist nicht die Firmware von M-VAVE: Ihr Verhalten bitte [hier](https://github.com/sog-maker/plattenbau/issues) melden.

## Die sechs Häuser

| Haus | Tempo | Tonart | Stimmung |
| --- | --- | --- | --- |
| KIOSK | 86 | F-Moll | warmer Boom Bap, Rhodes und Vibraphon, Regen |
| KELLER | 70 | E phrygisch | Memphis: 808, Cowbell, dunkle Stimmen, roter Mond |
| HINTERHOF | 92 | Cis-Moll harmonisch | düsteres Klavier, Glocke, wenig Drums |
| FAHRSTUHL | 78 | Es-Dur | Jazz im Aufzug: Vibraphon, Rhodes, Ride |
| NACHTBUS | 74 | A-Moll | Streicher, Sub, Pfeifen, Schnee; der Bus kommt alle acht Takte |
| DACH | 96 | G-Dur | Soul mit Orgel; die Sonne geht mit dem Song auf |

Alle Songs sind von Hand geschrieben, je 44 Takte lang (etwa zwei bis zweieinhalb Minuten). Danach fährt die Kamera zum nächsten Haus. Nichts wird ausgewürfelt.

Etagen von oben: LEAD, KEYS, BASS, HATS, SNARE, KICK.

## Bedienung

| Am FM-1 | Wirkung |
| --- | --- |
| PLAY | Start, Stopp |
| 16 weiße Tasten | Fenster 1 bis 16 der gewählten Etage an und aus; die Änderung gilt in jedem Takt dieses Hauses |
| Fenstertaste halten + KNOB 1 / 2 / 3 | Tonhöhe (Lead, Keys, Bass) / Stärke / ein bis vier Schläge in diesem Schritt |
| schwarze Tasten 1 bis 6 | Etage wählen; noch einmal drücken: ihr Licht aus oder an |
| schwarze Tasten 7 bis 11 | FILTER, STUTTER, TAPE STOP, ECHO, BLACKOUT: kurz drücken rastet ein, halten wirkt nur solange |
| OCT- / OCT+ | eine Etage tiefer / höher (bei NOTES: Oktave) |
| ALGORITHM | Etage |
| PRESET | nächstes oder voriges Haus, ab dem nächsten Takt |
| SELECT | Tempo, 50 bis 180 BPM |
| KNOB 1 bis 4 | TONE, LENGTH, DIRT, SPACE der Etage |
| FX | DUST, DRIVE, ECHO, HALL |
| ENV | SWING, HUMAN, PUMP, WOW |
| LFO | WEATHER, SKY (Tageszeit), RAIN SOUND |
| SEL | KNOB 1: KEY (Tonart), KNOB 2: SOUND (Klang der Etage) |
| GLO | Mixer: weiße Tasten stellen die gewählte Etage; KNOB 1 bis 4, SELECT und PRESET die sechs Etagen von oben |
| SEQ | weiße Tasten spielen Noten der Tonleiter statt Fenster |
| REC | öffnet die Noten und startet; Gespieltes wird auf Sechzehntel gerundet in die Fenster geschrieben |
| EDIT | dieser Teil (vier Takte) bleibt, oder der Song geht weiter |
| ARP | Fill bis zum nächsten Takt |
| SAVE | zehn Plätze: KNOB 1 wählt, KNOB 2 nach rechts lädt, SAVE noch einmal speichert das gezeigte Haus mit seinen Fenstern |
| HOME | Seite zu; ist keine offen: das Haus, wie es geschrieben ist |

Auf einer Drum-Etage schlagen die weißen Tasten bei NOTES nach rechts härter, je vier Stufen; auf HATS spielen die oberen acht Tasten die offene Hi-Hat.

Texte stehen auf einer Reklametafel, die nur beim Drehen und beim Seitenwechsel über der Straße hochfährt. Beim Einschalten ist STUDIO leer. PRESET nach rechts führt durch KIOSK, KELLER, HINTERHOF, FAHRSTUHL, NACHTBUS und DACH. Beim Zurückwechseln bleibt dein Entwurf erhalten. Gespeicherte Projekte mit SAVE öffnen, mit K1 auswählen und mit K2 nach rechts laden.

### Klänge

| Etage | SOUND (SEL, KNOB 2) |
| --- | --- |
| LEAD | Bell, Cowbell, Vibes, Whistle |
| KEYS | Rhodes, Piano, Strings, Voices, Organ |
| BASS | Round, 808, Sub, Pick |
| HATS | Hat, Shaker, Ride |
| SNARE | Snare, Clap, Rim |
| KICK | Kick, Long, Felt |

### MIDI und USB-Audio

USB-MIDI-Eingang: Kanal 1 bis 6 spielt die Etagen von oben; Kanal 16, Note 0 bis 15, sind die Fenster 1 bis 16 der gewählten Etage; CC 123 auf Kanal 1 bis 6 lässt alle Töne los. USB-MIDI-Ausgang: Kanal 9 bis 14 gibt aus, was das Haus selbst spielt, Kanal 1 bis 6 die gespielten Tasten.

Den Klang gibt es auch über USB-Audio, als Stereo-Summe; während der Computer aufnimmt, ist der Ausgang des FM-1 stumm.

SAVE öffnen und K3 nach rechts drehen, um ein leeres STUDIO mit 16 Schritten zu erstellen. Vorher eigene Änderungen speichern. Etage wählen und mit SEL und K2 den Sound einstellen. Bei gestoppter Wiedergabe wählt SEL mit K3 die interne Uhr, MIDI-Clock-Ausgabe oder externe Synchronisation. USB-Audio überträgt die Stereosumme.

## Installieren

Eigene Firmware, auf eigene Gefahr; der Weg zurück steht unten.

Das Aufspielen ersetzt die Firmware des FM-1 und kann dort gespeicherte Daten überschreiben. Vorher sichern, was bleiben soll.

**Laden:** `plattenbau-0.1.3.fwsc` aus dem neuesten Release, mit `SHA256SUMS` prüfen.

**Mit Python 3:**

    git clone --recursive https://github.com/charlesvestal/fm1-base
    pip install mido python-rtmidi
    python fm1-base/tools/fm1_install.py plattenbau-0.1.3.fwsc

**Anschließen:** das FM-1 per USB verbinden und Programme schließen, die seinen MIDI-Port benutzen. Nicht abziehen, bis das Programm fertig meldet.

**Zurück zur Original-Firmware:** die M-VAVE-Firmware (oder eine andere FM-1-Firmware) auf demselben Weg mit ihrer `.fwsc`-Datei aufspielen.

Schritt für Schritt: [INSTALL.de.md](INSTALL.de.md) · [English](INSTALL.md).

## Dokumentation

| | English | Deutsch |
| --- | --- | --- |
| Überblick | [README.md](README.md) | [README.de.md](README.de.md) |
| Installation | [INSTALL.md](INSTALL.md) | [INSTALL.de.md](INSTALL.de.md) |
| Spickzettel | [PLATTENBAU-Cheat-Sheet.pdf](docs/cheatsheet/PLATTENBAU-Cheat-Sheet.pdf) | [PLATTENBAU-Cheat-Sheet-DE.pdf](docs/cheatsheet/PLATTENBAU-Cheat-Sheet-DE.pdf) |
| Änderungen | [CHANGELOG.md](CHANGELOG.md) | dieselbe Datei |
| Lizenzen und Herkunft | [LICENSING.md](LICENSING.md), [CREDITS.md](CREDITS.md) | dieselben Dateien |

## Selbst bauen

Linux oder WSL, mit Python 3 und Pillow, der JieLi-Toolchain und den Dateien des AC79 SDK (siehe die Anleitung von [fm1-base](https://github.com/charlesvestal/fm1-base)):

    export AC79_SDK=... JIELI_TOOLCHAIN=...
    ./build.sh

Das Paket liegt in `app/build/plattenbau-0.1.3.fwsc`. `build.sh` holt fm1-base in einem festen Stand und spielt `app/base.patch` ein.

Die Browser-Version braucht Emscripten; nach `build.sh`: `python3 fm1-base/tools/build.py app --web`, die Seite liegt in `app/build/emu/`.

## Wenn das Gerät nicht startet

Siehe [INSTALL.de.md](INSTALL.de.md#wenn-das-gerät-nicht-startet).

## Hilfe

Fehler und Fragen: [ein Issue öffnen](https://github.com/sog-maker/plattenbau/issues).

## Herkunft

- [fm1-base](https://github.com/charlesvestal/fm1-base) von Charles Vestal: Plattform, Bau- und Installationswerkzeuge, Simulator.
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) von Leo Kuroshita: die Hardware-Schicht, und Felucca, aus dem viel davon entstanden ist.
- Lo-Fi Train, unsere eigene Firmware: Hall, E-Piano, Pad, runder Bass, Speicherplätze und Ereignis-Warteschlange sind daraus weiterentwickelt.
- [NULL CHANNEL](https://github.com/hacha/nullchannel) von hacha: nur Anregung für das Bild, kein Code übernommen.
- Alle Namen und Lizenzen: [CREDITS.md](CREDITS.md).

## Lizenz

MPL-2.0. Copyright (C) 2026 Schlensog Audio Lab; die Plattform-Teile von ihren Autoren, siehe [LICENSING.md](LICENSING.md).

M-VAVE und FM-1 gehören ihren Inhabern. Dieses Projekt ist nicht mit ihnen verbunden. Benutzung auf eigene Gefahr.
