<p align="center">
  <img src="docs/img/banner.png" alt="PLATTENBAU" width="720">
</p>

<p align="center"><b>A groovebox firmware for the M-VAVE FM-1: a tower block at night that plays boom bap, Memphis and dark soul</b><br>
every floor is a track, every window a step: light on, sound on</p>

<p align="center">
  <a href="https://github.com/sog-maker/plattenbau/releases/latest"><img src="https://img.shields.io/github/v/release/sog-maker/plattenbau?label=release&color=c62d39" alt="Latest release"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MPL--2.0-blue.svg" alt="License: MPL-2.0"></a>
  <img src="https://img.shields.io/badge/hardware-M--VAVE%20FM--1-555" alt="Hardware: M-VAVE FM-1">
  <a href="https://sog-maker.github.io/plattenbau/"><img src="https://img.shields.io/badge/play-in%20the%20browser-ff5f8c" alt="Play in the browser"></a>
</p>

> **Status:** PLATTENBAU is new (0.x). Its program has been run on a real FM-1, tried as a development build of this version: installed from another firmware and from the stock V15, and V15 installed again over it. Please [report](https://github.com/sog-maker/plattenbau/issues) anything that goes wrong.

<p align="center"><b>Try it first:</b> <a href="https://sog-maker.github.io/plattenbau/">play it in the browser</a><br>
<b>New to PLATTENBAU?</b> Read the <a href="#controls">controls</a>, keep the <a href="docs/cheatsheet/PLATTENBAU-Cheat-Sheet.pdf">cheat sheet</a> (<a href="docs/cheatsheet/PLATTENBAU-Cheat-Sheet-DE.pdf">Deutsch</a>) next to the unit, and follow the <a href="INSTALL.md">installation</a>.</p>

<p align="center"><img src="docs/img/screens.png" alt="The six houses, the FX page and a knob on PLATTENBAU" width="720"></p>

PLATTENBAU is a tower block at night. Its six floors are six tracks, and the sixteen windows of a floor are the sixteen steps of a bar. Six houses are six written songs that play by themselves, one after the other, while you switch lights, play notes and pull the effects. Every sound is computed; there are no samples.

PLATTENBAU is free software. It is built on [fm1-base](https://github.com/charlesvestal/fm1-base), the platform layer for FM-1 firmwares, and it is not M-VAVE's firmware: please report its behaviour [here](https://github.com/sog-maker/plattenbau/issues).

## The six houses

| House | Tempo | Key | Mood |
| --- | --- | --- | --- |
| KIOSK | 86 | F minor | warm boom bap, Rhodes and vibraphone, rain |
| KELLER (cellar) | 70 | E Phrygian | Memphis: 808, cowbell, dark voices, a red moon |
| HINTERHOF (backyard) | 92 | C# harmonic minor | gloomy piano, bell, few drums |
| FAHRSTUHL (lift) | 78 | E flat major | elevator jazz: vibraphone, Rhodes, ride |
| NACHTBUS (night bus) | 74 | A minor | strings, sub, whistle, snow; the bus comes every eight bars |
| DACH (roof) | 96 | G major | soul with organ; the sun rises with the song |

Each song is written by hand and 44 bars long (about two to two and a half minutes). Then the camera drives on to the next house. Nothing is left to chance.

Floors from the top: LEAD, KEYS, BASS, HATS, SNARE, KICK.

## Controls

| On the FM-1 | What it does |
| --- | --- |
| PLAY | start, stop |
| 16 white keys | windows 1 to 16 of the selected floor, on and off; the change holds in every bar of this house |
| hold a window key + KNOB 1 / 2 / 3 | pitch (lead, keys, bass) / strength / one to four hits in this step |
| black keys 1 to 6 | choose the floor; press again: its light off or on |
| black keys 7 to 11 | FILTER, STUTTER, TAPE STOP, ECHO, BLACKOUT: a tap latches, a hold lasts as long as you hold |
| OCT- / OCT+ | one floor down / up (in NOTES: octave) |
| ALGORITHM | floor |
| PRESET | next or previous house, from the next bar |
| SELECT | tempo, 50 to 180 BPM |
| KNOB 1 to 4 | TONE, LENGTH, DIRT, SPACE of the floor |
| FX | DUST, DRIVE, ECHO, HALL |
| ENV | SWING, HUMAN, PUMP, WOW |
| LFO | WEATHER, SKY (time of day), RAIN SOUND |
| SEL | KNOB 1: KEY, KNOB 2: SOUND of the floor |
| GLO | mixer: white keys set the selected floor; KNOB 1 to 4, SELECT and PRESET the six floors from the top |
| SEQ | white keys play notes of the scale instead of windows |
| REC | opens the notes and starts; what you play is written into the windows, rounded to sixteenths |
| EDIT | stay on this part (four bars), or let the song move on |
| ARP | a fill until the next bar |
| SAVE | ten slots: KNOB 1 chooses, KNOB 2 to the right loads, SAVE again stores the shown house with its windows |
| HOME | closes the page; with no page open: the house as it was written |

On a drum floor in NOTES the white keys hit harder to the right, four at a time; on HATS the upper eight keys play the open hat.

Text appears on a billboard that rises above the street only when you turn a knob or change a page. Power on into an empty STUDIO. Turn PRESET right for KIOSK, KELLER, HINTERHOF, FAHRSTUHL, NACHTBUS and DACH. Return to STUDIO to continue editing. Load saved projects with SAVE, K1 to choose the slot and K2 to the right.

### Sounds

| Floor | SOUND (SEL, KNOB 2) |
| --- | --- |
| LEAD | bell, cowbell, vibes, whistle |
| KEYS | Rhodes, piano, strings, voices, organ |
| BASS | round, 808, sub, pick |
| HATS | hat, shaker, ride |
| SNARE | snare, clap, rim |
| KICK | kick, long, felt |

### MIDI and USB audio

USB MIDI in: channels 1 to 6 play the floors from the top; channel 16, notes 0 to 15, are the windows 1 to 16 of the selected floor; CC 123 on channels 1 to 6 releases all notes. USB MIDI out: channels 9 to 14 carry what the house plays itself, channels 1 to 6 the keys you play.

The sound is also available over USB audio, as the stereo sum; while the computer records, the FM-1's own output is silent.

STUDIO adds a blank 16-step house with six selectable track sounds. Open SAVE and turn K3 right to create it. Select a floor, then use SEL and K2 to choose its sound. Save before creating another house.

With playback stopped, SEL and K3 select internal timing, USB MIDI clock output or external clock input. The update also improves note timing, MIDI note release, mixer smoothing and save consistency.

USB audio is stereo only.

## Install

Custom firmware, at your own risk; the way back is below.

Installing replaces the firmware on your FM-1 and can overwrite data saved on it. Back up what you want to keep.

**Download** `plattenbau-0.1.3.fwsc` from the latest release and check it against `SHA256SUMS`.

**With Python 3:**

    git clone --recursive https://github.com/charlesvestal/fm1-base
    pip install mido python-rtmidi
    python fm1-base/tools/fm1_install.py plattenbau-0.1.3.fwsc

**Connecting:** connect the FM-1 by USB and close programs that use its MIDI port. Do not unplug it until the installer reports that it is done.

**Back to the official firmware:** install the stock M-VAVE firmware (or any other FM-1 firmware) the same way, with its own `.fwsc` file.

Step by step: [INSTALL.md](INSTALL.md) · [Deutsch](INSTALL.de.md).

## Documentation

| | English | Deutsch |
| --- | --- | --- |
| Overview | [README.md](README.md) | [README.de.md](README.de.md) |
| Installation | [INSTALL.md](INSTALL.md) | [INSTALL.de.md](INSTALL.de.md) |
| Cheat sheet | [PLATTENBAU-Cheat-Sheet.pdf](docs/cheatsheet/PLATTENBAU-Cheat-Sheet.pdf) | [PLATTENBAU-Cheat-Sheet-DE.pdf](docs/cheatsheet/PLATTENBAU-Cheat-Sheet-DE.pdf) |
| Changes | [CHANGELOG.md](CHANGELOG.md) | the same file |
| Licences and credits | [LICENSING.md](LICENSING.md), [CREDITS.md](CREDITS.md) | the same files |

## Build from source

Linux or WSL, with Python 3 and Pillow, the JieLi toolchain and the AC79 SDK files (see the [fm1-base](https://github.com/charlesvestal/fm1-base) instructions):

    export AC79_SDK=... JIELI_TOOLCHAIN=...
    ./build.sh

The package is `app/build/plattenbau-0.1.3.fwsc`. `build.sh` fetches fm1-base at a fixed commit and applies `app/base.patch`.

The browser version needs Emscripten; after `build.sh`: `python3 fm1-base/tools/build.py app --web`, the page is in `app/build/emu/`.

## If the device does not start

See [INSTALL.md](INSTALL.md#if-the-device-does-not-start).

## Support

Bugs and questions: [open an issue](https://github.com/sog-maker/plattenbau/issues).

## Credits

- [fm1-base](https://github.com/charlesvestal/fm1-base) by Charles Vestal: the platform layer, the build and install tools, the simulator.
- [felucca-bsp](https://github.com/hugelton/felucca-bsp) by Leo Kuroshita: the hardware layer, and Felucca, which much of it grew from.
- Lo-Fi Train, our own firmware: the hall, the electric piano, the pad, the round bass, the save slots and the event queue grew from it.
- [NULL CHANNEL](https://github.com/hacha/nullchannel) by hacha: visual inspiration only, no code taken.
- All names and licences: [CREDITS.md](CREDITS.md).

## Licence

MPL-2.0. Copyright (C) 2026 Schlensog Audio Lab; platform parts by their authors, see [LICENSING.md](LICENSING.md).

M-VAVE and FM-1 belong to their owners. This project is not affiliated with them. Use at your own risk.
