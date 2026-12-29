# Installing PLATTENBAU

PLATTENBAU is new: a development build of this version has been run on a real FM-1. Install it at your own risk.

Installing replaces the firmware on your FM-1 and can overwrite data saved on it. Back up what you want to keep.

1. Download `plattenbau-0.1.2.fwsc` and `SHA256SUMS` from the latest release and check the file against the sum.
2. Get the tools: `git clone --recursive https://github.com/charlesvestal/fm1-base`, then `pip install mido python-rtmidi`.
3. Connect the FM-1 by USB, close programs that use its MIDI port.
4. Run `python fm1-base/tools/fm1_install.py plattenbau-0.1.2.fwsc` and do not unplug until it reports that it is done.

## The way back

Install the stock M-VAVE firmware (or any other FM-1 firmware) the same way, with its own `.fwsc` file.

## If the device does not start

The platform layer (fm1-base) shows a SAFE MODE screen when the firmware crashes twice while starting. USB stays on there: install a firmware again as above. PLAY tries to start once more, REC opens the chip's own update mode. See the [fm1-base](https://github.com/charlesvestal/fm1-base) instructions for further ways to recover. None of this has been tried with PLATTENBAU on a real unit.
