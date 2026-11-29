# EQPlugin

An eight-band parametric equalizer, available as a standalone app and as a CLAP plugin. The signal processing runs on [DSPlib](https://github.com/aaronstrachardt/DSPlib), my own C++20 DSP library; JUCE provides the plugin shell and the user interface.

![EQ Demo](assets/eq-demo.gif)

## Features

- **Eight bands**, each switchable between lowpass, highpass, bandpass, notch, peaking, low shelf, high shelf and allpass.
- **Variable slopes:** lowpass and highpass are Butterworth cascades of order 1 to 8 (6 to 48 dB per octave). The other types are RBJ cookbook biquads.
- **Smooth parameter changes:** frequency, Q and gain glide to their targets instead of jumping, so automation and dragging do not click.
- **Interactive response curve:** drag a node to set frequency and gain, scroll to change Q, right-click to pick the filter type, and click the curve to add a band.
- **Live spectrum analyzer** of the output signal, drawn behind the curve.

## How it works

- **DSP in a separate library.** Filter design, the biquad cascades, the parametric EQ, the FFT and the spectrum analyzer all live in DSPlib and know nothing about JUCE. The plugin only maps host parameters to the library.
- **Real-time safe audio path.** Processing does not allocate. Frequency glides in octaves, and coefficients are redesigned every 32 samples along the glide.
- **Lock-free metering.** The audio thread writes samples into a lock-free FIFO. The GUI thread reads them 30 times a second and runs a Hann-windowed 2048-point FFT.
- **The curve matches the audio.** The plotted response is evaluated from biquad coefficients designed by the same function the audio path uses.
- **Host integration.** All band parameters are exposed to the host and can be automated.

## Build

Requires CMake 3.22 or newer and a C++20 compiler.

```sh
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The standalone app and the CLAP plugin end up in `build/EQPlugin_artefacts/Release/`.

## Authorship and AI use

DSPlib is entirely my own work. AI was used there only to rephrase documentation and to write parts of the unit tests.

In this plugin, the JUCE front-end integration was written with AI assistance.
