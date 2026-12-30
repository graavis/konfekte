# konfekte

Fast, sweet, hyperpop drums that program themselves. Mac: Audio Unit, VST3 and an app.

- 8 kits you can mix drum by drum, 40 grooves of 18 blocks each, a Chaos knob and 8 effects.
- Click a block to hear it, drag it onto a track to use it.

Build on a Mac: `./installer/build-mac.sh`, which puts the installer in `dist/`. Tests: configure with `-DKONFEKTE_TESTS=ON` and run `KonfekteTest <folder for pictures>`; `KonfekteTest --film <folder>` makes the frames and sound of a demo video.

`tools/pack.py` makes the files in `assets/` from the rendered sounds. `design/window.py` draws the still parts of the window.

Before any public release: check the rights to the TR-505 and LinnDrum samples (see `installer/CREDITS.txt`).

Licence: AGPL v3.
