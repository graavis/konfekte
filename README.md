# Konfekte

> kawaii drums that program themselves

A drum plugin for hyperpop and other fast, sweet, slightly unhinged music, with grooves you drag into your song. *Konfekte* is Latvian for "candy".

![The Konfekte window, moving with the beat](docs/window.gif)

- **40 grooves:** each has intros, verses, choruses, fills, breaks and endings, 720 blocks in all. Click a block to hear it, then drag it onto a track as MIDI or audio.
- **Chaos:** one big knob that adds rolls, stutters and extra hits, and never takes a kick away. New chaos gives you different ones.
- **8 kits you can mix drum by drum:** Sparkle, Rave Kitty, Crunch, Bubblegum, Flip Phone, Lip Gloss, Slushie and Tamagotchi. A padlock keeps a drum in place while you change the rest.
- **10 drums, each with its own window:** length, pitch, tone and reverb, plus goofier things like Drunk, Stutter, Dive and Backwards.
- **Break loops:** a second layer of drums under the groove, from Sprinkles to Stompy.
- **8 master effects:** Loud, Sparkle, Nightcore, Crush, Pump, Space, Chop and Alive.
- **Dice:** rolls a new mix of kits for you.
- **12 stereo outputs:** if you want to mix the drums yourself.
- **Your own sounds:** swap any drum for your own samples.

**Listen:** [idol sprint](docs/audio/idol-sprint.mp3) · [jersey jelly](docs/audio/jersey-jelly.mp3) · [happy rave](docs/audio/happy-rave.mp3) · [candy break, chaos at 80](docs/audio/candy-break-chaos.mp3)

| Pick a groove | Bend a drum |
|---|---|
| ![The groove browser, with filters for style and tempo](docs/grooves.png) | ![The window of one drum, with its sound, mix and goofy settings](docs/drum.png) |

## How to use it

1. **Play a groove.** Pick one at the top, then click a block at the bottom.
2. **Drag it into your song.** It lands as MIDI on a Konfekte track. If your music app offers to import the tempo, say yes to get the groove's own speed.
3. **Turn up Chaos** until it's too much, then go back a little.
4. **Mix the drums.** Every star is a drum. The arrows under it change its kit, and the bar is its volume.
5. **In a hurry?** Press Dice until it sounds good.

The **?** button in the window shows this too. Double-click any knob to reset it.

## Install

| | Mac |
|---|---|
| Download | [The `.pkg` on the Releases page](../../releases/latest) |
| Format | Audio Unit and VST®3, and an app that works on its own |
| Works in | Music apps that load either format, such as Logic Pro, Ableton Live, Cubase and Bitwig Studio |
| Needs | macOS 11 or later, Apple silicon or Intel |

<img src="docs/vst-compatible-logo.png" alt="VST Compatible" width="110">

Close your music app and open the `.pkg`. The installer is not signed, so macOS may block it the first time. If it does, go to System Settings > Privacy & Security and choose Open Anyway.

In Logic, Konfekte is then under AU Instruments > internetadraugi > Konfekte. If it doesn't show up, restart Logic.

**Updating:** open the new `.pkg` the same way. It replaces the old version and removes other copies of Konfekte, and leaves your saved kits, settings and sounds alone.

There is no Windows or Linux version yet.

## Your own sounds

In Konfekte, go to Settings and press Open folder. Drop your files into a drum's folder and press Reload. The READ ME in that folder explains the file names.

## Update notice

Konfekte can show a small notice when a newer version is out. It asks GitHub for the newest version number at most once a day, only when you open its window, and sends nothing about you or your music. It never downloads or installs anything. To turn it off, go to Settings and switch off "Tell me about new versions". To build a copy that never uses the network, leave `KONFEKTE_UPDATE_REPO` in `CMakeLists.txt` empty.

## What has been tested

The Mac version is built and tested [by GitHub](../../actions). That includes Konfekte's own tests, Apple's `auval` for the Audio Unit, pluginval for both formats, and an update from the last release that opens a song saved in it. The music apps in the table are not part of these tests.

## Build

You need a Mac with Xcode or its command line tools, CMake 3.22 or newer, and an internet connection the first time, since JUCE is downloaded.

    ./installer/build-mac.sh

The installer ends up in `dist/`. For the tests, configure with `-DKONFEKTE_TESTS=ON`, build `KonfekteTest`, and run it with a folder for its pictures of the window. `KonfekteTest --film <folder>` makes the pictures and sound for a video.

**New release:** raise the version in `CMakeLists.txt`, write what changed in `installer/notes.md` and push. When the Build run is green, start the Release workflow with that run's id. It makes a draft, which you publish on the Releases page.

## Where things are

| Folder | What is in it |
|---|---|
| `Source/` | `Library`: drum sounds, grooves and saved kits. `Chaos`: the extra hits and break loops. `Engine`: everything that makes sound. `Processor`: parameters, kits, dragging, saving. `Editor`: the window. `Updates`: the notice about new versions |
| `assets/` | The drum hits, the grooves, the picture behind the window and the typeface |
| `design/` | The script that draws the still parts of the window |
| `installer/` | The Mac installer, release notes and credits |
| `tests/` | The test program |
| `tools/` | The script that packs the sounds and grooves |
| `docs/` | Pictures and sound examples for this page |

## Licence

- **Code:** [GNU AGPL v3](LICENSE), the open licence of [JUCE](https://juce.com), which Konfekte is built with. If you share a changed version, share its code too.
- **Sounds and grooves:** they keep their own terms, listed in [SOUNDS.md](SOUNDS.md).
- **Typeface:** Fredoka, under the [SIL Open Font License](assets/OFL.txt).
- **The VST Compatible logo** belongs to Steinberg.

VST is a registered trademark of Steinberg Media Technologies GmbH. Konfekte is not affiliated with or endorsed by Apple, Steinberg or the makers of the music apps named here.
