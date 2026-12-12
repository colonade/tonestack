FakeEi MFC42 Filter (after Akai MFC42) - CLAP and VST3 plugin for REAPER and other hosts (Linux x86-64 and ARM64, Windows x86-64)
Version 1.5

Two formats, one engine
  FakeEi_MFC42.clap and FakeEi_MFC42.vst3 contain the same code and sound
  identical. Use whichever your DAW prefers. CLAP is the native format, the
  VST3 is built from it with clap-wrapper (free-audio, MIT) and the VST3 SDK
  3.8 (Steinberg, MIT). A project saved with one format does not load its
  settings into the other.
  Third-party licenses: THIRD-PARTY-LICENSES.txt.

Updating
  Close REAPER first. Copying a new .clap over the file a running REAPER has
  loaded makes REAPER crash (at once or a while later). scripts/update-
  tonestack.sh refuses to run while REAPER is open and never overwrites a
  plugin file in place.

Installation (CLAP)
  mkdir -p ~/.clap && cp FakeEi_MFC42.clap ~/.clap/
  In REAPER: Options > Preferences > Plug-ins > CLAP: add ~/.clap to the
  path if it is not there and press "Re-scan". The plugin then appears in
  the FX browser under CLAP as "FakeEi MFC42 Filter (after Akai MFC42)".

Installation (VST3)
  mkdir -p ~/.vst3 && cp -r FakeEi_MFC42.vst3 ~/.vst3/
  (FakeEi_MFC42.vst3 is a folder - copy it as a whole.) Then "Re-scan".

What it is
  The analog filter module Akai MFC42 (2001), computed from the factory
  schematic (PC FILTER/JACK/PHASER BLK, PC OPERATION BLK, block diagram):
    - four identical state-variable filter cells: summing amps NJM4558 with
      47k, integrators NJM2082 with 180 pF, SSM2164 VCAs with 30k in front of
      the integrators and in the band-pass feedback (resonance). Cutoff
      f0 = g x 29.5 kHz (g = gain of the SSM2164, -33 mV/dB at its control
      pin), Q = 30k / (47k x resonance VCA gain).
    - mono channel 2 / 4 / 8 poles (cells 1, 1-2, 1-4), stereo channel
      2 / 4 poles (left cells 3 / 3-1, right 4 / 4-2); mono 8 poles and
      stereo 4 poles use the same cells, so one of them is bypassed (as on
      the unit). Low pass, high pass, band pass or notch per channel;
      resonance up to self-oscillation.
    - level and pan of the mono channel and level of the stereo channel
      through further SSM2164, summing amps.
    - phaser (as read from the schematic scan): summing amp IC16A (input, and
      a fixed positive feedback from the phaser output through a 219 Hz high
      pass, 22k / 47k), four all-pass stages with LM13700 (27k / 1k / 27k
      divider, 3300 pF, tanh transfer of the OTA), mix of dry (27k, taken after
      IC16A) and phase-shifted signal (47k) into 18k; an analog switch selects
      the phaser output or the plain input.
    - distortion: gain about 21 (4.7k / 100k; the 100k is not clearly legible
      in the scan), 10 uF and 2.2k in series, two diodes 1SS133 to ground with
      0.015 uF, VCA for DISTORTION OUTPUT.
    - output EQ of the operation board (Baxandall: 3.3k, 0.1 uF, 10k lin,
      1.8k, 8.2 nF; 1k in front from the main board), MAIN VOLUME and the
      output amplifier (1 + 47k / 8.2k).
  Every filter cell is discretised exactly for each control tick of the
  firmware (matrix exponential, input linear between samples), at twice
  or (parameter Quality) four times the sample rate (at most about 200 kHz
  inside). "Akai" is a trademark of
  its owner; this plugin is independent. Details: docs/mfc42/SCHALTPLAN.md
  in the repository.

  Checked (engine/tests/mfc42test.cpp):
    - cell model against a netlist of the schematic values (op-amps, VCAs
      as controlled current sources): equal within 6e-5 (relative)
    - cutoff and Q against the formula of the ideal state-variable filter:
      exact
    - time-domain cell against its small-signal response: within 0.25 dB up
      to 5 kHz at 96 kHz; the error falls with the square of the sample time
    - self-oscillation at high RESONANCE, pitch = cutoff (0.13 % off at
      20 kHz)
    - EQ: -2.3 dB flat in the middle (the 1k in front), LOW +9 / -11 dB at
      30 Hz, HIGH +9 / -10 dB at 10 kHz
    - phaser notch -10 dB at the all-pass frequency (theory -10.9 dB)
    - 300 random settings with a 0 dBFS input: finite, output within the
      op-amp limit

  Estimated (the firmware sits in the mask ROM of the CPU and is not
  available; to be replaced by measurements, docs/mfc42/MESSPLAN.md):
    - CUTOFF 0 ... 127 -> 20 Hz ... 20 kHz (logarithmic); RESONANCE
      0 ... 127 -> 0 ... -76 dB at the resonance VCA (the full range of the
      12-bit DAC, 0 ... 2.5 V), quadratic over the travel; LEVEL, PAN
      (constant power) and DISTORTION OUTPUT with gain = travel squared
    - LFO rate 0.05 ... 20 Hz, envelope times 2 ms ... 5 s, phaser 0.05 ...
      10 Hz with up to 2.6 octaves of sweep from 340 Hz; control tick 1 kHz;
      the control voltages glide to each new value within one tick (since
      1.4; on the unit CUTOFF sweeps smoothly according to an owner)
    - lag of the op-amps (like a 1 MHz low pass per integrator); it decides
      from which RESONANCE a cell oscillates on its own. At low cutoff
      frequencies the oscillation builds up slowly.
    - op-amp output limit +-7.5 V (supplies +-9 V), diodes like 1N4148,
      noise of the SSM2164 from its data sheet (-94 dBu)

  Differences from the unit:
    - no MIDI: CLOCK "Host tempo" follows the tempo and song position of the
      host instead of MIDI clock; the automatable parameter "Trigger"
      replaces note-on as envelope trigger.
    - no phono input stage.

Parameters
  Mono and stereo channel: Cutoff, Resonance, Level (0 ... 127 as on the
  unit, continuous), Mono pan, Poles (Off / 2 / 4 / 8, stereo Off / 2 / 4), Filter type
  (Low pass / High pass / Band pass / Notch), Link (stereo cutoff follows
  the mono cutoff), Invert (with link: mirrored), Mono input and Stereo
  input (0 ... 10, analog pots).
  Groove modulator: Modulation (Off / LFO / Envelope), LFO wave (Triangle /
  Square / Sawtooth / Random), Destination (Mono / Stereo channel),
  Modulate cutoff, Modulate resonance, Depth (64 = none, below inverted),
  Rate (free clock), L-R phase (0 ... 180 degrees between the stereo sides,
  LFO only), Attack, Decay, Sustain, Release, Trigger, Clock (Rate (free) /
  Tempo (BPM, tap) / Host tempo), Tempo (30 ... 300 BPM), Beat (2/1 ...
  1/16), Triplet.
  Effects and output: Phaser, Phaser speed, Phaser depth, Distortion,
  Distortion output, EQ high, EQ low, Main volume (0 ... 10).
  Model: Input routing (Stereo channel / Mono channel (L+R)/2 / Both
  channels), Level: 0 dBFS = dBu at the inputs (0 ... 30, default +16),
  Output level (-24 ... +24 dB).
  With the filters, modulation and effects off, the EQ in the middle and
  MAIN VOLUME at 6 the plugin passes the signal at about unity gain.

User interface
  Own panel design (no photo, no logo, not a copy of the Akai panel):
  knobs, buttons with red lamps, a tempo display, the MOD lamp (modulation
  value), TAP lamp (beat) and PEAK lamp (output limit). Pole buttons: press
  again = channel off. WAVE and CLOCK step through their settings, TAP
  measures the tempo from the last taps (and switches CLOCK to BPM),
  TRIGGER fires the envelope while held. Knobs: drag vertically, mouse
  wheel, double-click = default. Below the panel: drive of the input,
  filter cells and summing amps, of the phaser OTAs and of the output
  amplifier, the state as text, LEVEL and OUTPUT, and the
  frequency response of the filter channel with the EQ (small signal,
  without modulation). Window resizable. Needs libcairo2 and libX11.

Latency and CPU
  64 samples (oversampling filter), at all settings, also with Quality 4x.
  About 3 % of one core at 48 kHz with the default setting, about 20 % with
  all four cells, LFO, phaser and distortion (4x: about twice). After 2 s of
  silence at the input (and a silent output) the plugin goes idle, but not
  while a filter oscillates by itself; the LFO keeps running. Any parameter
  change wakes it.

Changes
  1.5  Why it distorted (feedback with LEVEL +24 dBu, band pass and phaser on):
       the phaser's OTA all-passes (NJM13700) work without their linearising
       diodes (pin 2/15 open in the schematic, checked again at the original
       scan resolution) and see (X + Y)/29 at their inputs, so they saturate
       early: about 1 % THD from -26 to -20 dBFS at LEVEL +16 dBu (sine,
       depending on frequency). With +24 dBu the input was also 8 dB above the
       unit's maximum input level (+16 dBm). The drive meters showed none of
       this. Changes:
       - Drive meters: three rows - input, filter + mix (now including the
         high-pass node and notch output of each cell, before limiting),
         phaser OTAs (100 % = OTA output current at its control current, from
         about 60 % roughly 1 % THD) and output IC1/IC2.
       - Input stages IC2A/B and IC3A are limited like op-amps at +-9 V (until
         1.4 a level above +16 dBu reached the filter cells unlimited). Below
         that the sound is unchanged.
       - Whether the original phaser distorts at the same level is not yet
         measured (docs/mfc42/MESSPLAN.md).
  1.4  Smooth control voltages (feedback from an owner of the original unit:
       the cutoff stepped in pitch jumps instead of sweeping smoothly):
       - Firmware knobs (CUTOFF, RESONANCE, LEVEL, PAN, DEPTH, RATE, ...) are
         continuous; until 1.3 they were rounded to whole steps 0 ... 127,
         which for CUTOFF meant pitch steps of 94 cent. Only the 12-bit DAC
         steps remain (CUTOFF: 3.7 cent per step, about 3200 steps over the
         range). Values are shown with one decimal.
       - The filter coefficients glide to each new control voltage over one
         firmware update (1 ms) instead of jumping: with the LFO or envelope on
         CUTOFF the 1 kHz zipper sidebands are gone (-75 dB before, now as low
         as a computation with an update at every sample, about -110 dB).
       - Saved settings load unchanged (whole values stay whole).
  1.3  Result of an independent review of every part, checked against the factory
       schematic scan:
       - Phaser rebuilt after the scan: IC16A sums the input and a fixed positive
         feedback through a high-pass from the phaser output; dry signal taken after
         IC16A. Notches at 0.41 and 2.41 x the all-pass frequency; switched on it is
         about 9 dB louder in the wide band and inverted, as in the circuit. Sweep
         range estimated from the control path (about 340 Hz ... 2 kHz). The sweep
         glides between firmware updates instead of stepping.
       - Distortion: 10 uF coupling capacitor in series (DC offsets shift the diodes
         as in the circuit), solver always converges (before: errors up to 0.45 V).
       - PHASER and DISTORTION cross-fade over 5 ms (the device clicks).
       - New parameter Quality: 2x or 4x oversampling (4x: far less aliasing of
         the distortion, more accurate treble; twice the CPU).
       - Envelope: TRIGGER is a gate (release when let go, also during attack or
         decay); the TRIGGER button switches LFO/ENVELOPE off (manual); a new trigger restarts
         from zero; decay and release times shown are durations; sustain follows
         the knob. Parameter changes and transport changes act at their sample
         inside the block. Random wave repeatable (tied to the cycle number).
       - DEPTH 64 = no modulation and PAN 64 = centre exactly. Firmware knobs work
         in whole steps 0 ... 127 like the device (continuous since 1.4).
       - Host tempo limited to 30 ... 300 BPM; without host tempo the last one is
         kept. The LFO keeps running while the plugin is idle.
       - Robust against NaN/Inf input; no denormal slowdown in the web version.
       - Curve shows resonance peaks and notches exactly, marks self-oscillation;
         the plugin does not go idle while a filter oscillates.
       - EQ computed at the oversampled rate (closer to the circuit in the treble),
         IC1 output limited, drive meters include the summing amps and IC1.
  1.2  A TRIGGER press that is released within the same audio block still starts the
       envelope. With the host clock the LFO follows the song position to the sample (before:
       up to 1 ms offset per block). The display shows the free RATE as soon as the knob moves.
  1.1  Renamed from "Kaskade 42" (new plugin ID de.tonestack.fakeei-mfc42: projects saved with
       1.0 do not load their settings into 1.1). TAP lamp blinks on the beat (quarter notes
       with tempo or host clock) and only while audio is processed; the MOD lamp is dark when
       idle. Drive meter counts only the filter cells in use. A saved state never restores
       TRIGGER as held.
  1.0  First version (as "Kaskade 42").
