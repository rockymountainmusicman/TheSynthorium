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

All three share the engine in `Source/dsp/Analog.h`. It runs at twice the sample rate, and every note has a circuit of its own that is not quite like the
others (Drift). The ranges are from Roland's published specifications; the ensemble's speeds are figures others have measured. The synth is chosen at the
top of the window, only the chosen one uses the processor, and each is found again as it was left.

## Building

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --parallel 4
    ctest --test-dir build -C Release

Every push builds the installers on GitHub. Download them from the run under **Actions**: `TheSynthorium-Setup.exe`, `TheSynthorium-Mac.pkg`,
`TheSynthorium-Linux.tar.gz`. They are not signed, so Windows and macOS warn the first time.
