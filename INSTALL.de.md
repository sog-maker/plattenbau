# PLATTENBAU installieren

PLATTENBAU ist neu: ein Entwicklungsstand dieser Version lief auf einem echten FM-1. Aufspielen auf eigene Gefahr.

Das Aufspielen ersetzt die Firmware des FM-1 und kann dort gespeicherte Daten überschreiben. Vorher sichern, was bleiben soll.

1. `plattenbau-0.1.1.fwsc` und `SHA256SUMS` aus dem neuesten Release laden und die Datei mit der Prüfsumme vergleichen.
2. Werkzeuge holen: `git clone --recursive https://github.com/charlesvestal/fm1-base`, dann `pip install mido python-rtmidi`.
3. Das FM-1 per USB verbinden, Programme schließen, die seinen MIDI-Port benutzen.
4. `python fm1-base/tools/fm1_install.py plattenbau-0.1.1.fwsc` starten und nicht abziehen, bis das Programm fertig meldet.

## Der Weg zurück

Die M-VAVE-Firmware (oder eine andere FM-1-Firmware) auf demselben Weg mit ihrer `.fwsc`-Datei aufspielen.

## Wenn das Gerät nicht startet

Die Plattform (fm1-base) zeigt den Bildschirm SAFE MODE, wenn die Firmware beim Starten zweimal abstürzt. USB bleibt dort an: wie oben erneut eine Firmware aufspielen. PLAY versucht den Start noch einmal, REC öffnet den Update-Modus des Chips. Weitere Wege zur Rettung stehen in der Anleitung von [fm1-base](https://github.com/charlesvestal/fm1-base). Nichts davon wurde mit PLATTENBAU auf einem echten Gerät ausprobiert.
