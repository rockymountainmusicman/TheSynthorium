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

## Building

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --parallel 4
    ctest --test-dir build -C Release

Every push builds the installers on GitHub. Download them from the run under **Actions**: `TheSynthorium-Setup.exe`, `TheSynthorium-Mac.pkg`,
`TheSynthorium-Linux.tar.gz`. They are not signed, so Windows and macOS warn the first time.
