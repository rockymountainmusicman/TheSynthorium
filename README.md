# The Synthorium

Classic synthesizers without samples, by Umberfield Audio. VST3 and standalone for Windows, Mac and Linux, and AU for the Mac. Part of the
Instrument Series, beside The Popcorn Machine and The Grand Marquee. The standalone app plays from any MIDI keyboard, and the Windows one offers
ASIO: both are under Options > Audio/MIDI Settings.

![The Synthorium](docs/TheSynthorium.png)

## Constellation '82

The first synthesizer in it, after a digital additive instrument of the early 1980s that gave every note its own handful of oscillators.

- **27 voices**, each of up to eight sine or triangle oscillators. An oscillator is either heard or bends the phase of another, and has its own
  loudness and pitch envelope of up to sixteen points.
- Every voice is written twice, for a soft and for a hard touch, and plays whatever lies between. **Timbre** sets the middle, **Timbre Touch** how far
  your playing moves it.
- **Two voices** at once: together on every key, or split across the keyboard. Sixteen notes.
- **Life** lets every oscillator drift by itself, so no two notes are quite the same. **Warmth** is the amplifier it leaves through.
- The mod wheel adds vibrato, pressing into the keys moves the timbre, the pitch wheel bends two semitones, and the sustain pedal works.
- Every star under the dome is an oscillator that is sounding. The dome stands still when nothing sounds.

The voices were written for The Synthorium. None is copied from the original instrument. Sources for how that worked: the
[Synergize manual](https://chinenual.github.io/synergize/docs) and [Aaron Lanterman's Synergy page](https://lanterman.ece.gatech.edu/?p=413).

## Comet '82

![Comet '82](docs/Comet-82.png)

One note at a time, for basses and leads, after Roland's SH-101 of 1982: saw, pulse, a sub oscillator one or two octaves down and noise, into a
four-stage filter that sings and at the far end whistles by itself. With an arpeggiator that follows the song. 14 presets.

## Aurora '84

![Aurora '84](docs/Aurora-84.png)

Six notes, for pads, strings and brass, after Roland's Juno-106 of 1984: one oscillator with saw, pulse, sub and noise for every note, the bass switch,
the same kind of filter, and the wide stereo ensemble in its I, II and I + II positions. 14 presets.

## Meridian '81

![Meridian '81](docs/Meridian-81.png)

The big one: eight notes of two oscillators each, after Roland's Jupiter-8 of 1981. The second oscillator can bend the first (Cross) and start it over
at every turn (Sync), the filter has an envelope of its own and two slopes, and the arpeggiator climbs over up to four octaves. 16 presets.

## Solstice '77

![Solstice '77](docs/Solstice-77.png)

After Yamaha's CS-80 of 1977: two complete synths under every key, eight notes. Each half has a high pass and a low pass filter one after the other, and a
pure sine that goes around them. A ring modulator with its own envelope, a scoop at the start of a note, and it feels how hard you press each key by
itself. 15 presets.

## Vulcan '80

![Vulcan '80](docs/Vulcan-80.png)

The heavy one, after Oberheim's OB-Xa of 1980: two oscillators to a circuit, a filter that is open at 12 dB and round at 24 dB, and circuits that can be
stacked. One, two or four of them play each key, or all sixteen play one: thirty-two saws at once. **Spread** tunes them apart, **Width** gives each its own
place from left to right. The open filter keeps its bass however much it resonates. 16 presets.

The Comet, the Aurora, the Meridian and the Vulcan share the engine in `Source/dsp/Analog.h`. It runs at twice the sample rate, and every note has a circuit of its own that is not quite like the
others (Drift). The ranges are from Roland's published specifications; the ensemble's speeds are figures others have measured. The synth is chosen at the
top of the window, only the chosen one uses the processor, and each is found again as it was left.

## MIDI and recording

![The MIDI page](docs/Midi.png)

- **Record** counts one bar and then writes down what you play, pedals, bends and pressure too, at the song's own tempo. Record again to add to it.
- **MIDI** opens the page with the notes. Open a MIDI file there, or drop one anywhere on the window. Move, stretch, add and remove notes, change how hard
  they are struck, and put them on the grid with **Tidy**. Undo takes back every step.
- **Score** shows the song as sheet music for two hands: any MIDI file, and whatever you record. The page follows the playing, a click on a note plays from
  there, and - and + make it smaller or larger. Scores open too (MusicXML: .musicxml, .xml and .mxl), shown as written and played with their repeats. A PDF or
  a photo of a score has to be turned into MusicXML by a score scanning program first.
- **Transpose**, beside the keys, moves what you play up or down by semitones, an octave each way. **Record** writes the notes you hear. Songs and MIDI files
  play as written, and presets leave it where it is.
- **Play** plays the song on whichever synth is chosen, while you turn its knobs.
- **Save MIDI** writes a file.
- The **space bar** plays and stops the song, whatever page is showing. In a DAW with DAW Sync on it is left to the DAW.
- **DAW Sync**, on the MIDI page, plays the song with your DAW: at its tempo, in its place, starting and stopping with it, and round its loops. The song begins at
  the start of the project. With Sync on and the DAW running, Record goes straight in at the DAW's place. Sessions saved before this version open with it off.
- **Drag to DAW** carries the song onto a track as MIDI. DAW Sync goes off then, so that the track and the song don't play at once.
- A small rhythm box with **Swing** keeps you company. It is for playing along and is not written into the MIDI file.
- The song is saved with your session, and the standalone app opens with it the next time. Drums in a MIDI file stay in it, but no synth plays them.

## Building

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --parallel 4
    ctest --test-dir build -C Release

Every push builds the installers on GitHub. Download them from the run under **Actions**: `TheSynthorium-Setup.exe`, `TheSynthorium-Mac.pkg`,
`TheSynthorium-Linux.tar.gz`. They are not signed, so Windows and macOS warn the first time.

## Bookends

The strip along the bottom puts the two amplifiers of Umberto's hand-built pedal around the whole plugin: a MOSFET booster with a
fixed 5k resistor and a Fetzer Valve JFET stage after the instrument, with a volume knob ahead of the JFET. It is off by default and then a plain wire, so songs
saved before it sound the same. **Volume** at 0 dB is as loud as without Bookends; higher is louder and warmer. Switched on, the
two stages add about one sample of delay (0.02 ms), which is not reported to the host. Factory presets leave the strip as it is.
