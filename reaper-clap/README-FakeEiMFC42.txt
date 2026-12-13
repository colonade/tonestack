FakeEi MFC42 Filter (after Akai MFC42) - CLAP and VST3 plugin for REAPER and other hosts (Linux x86-64 and ARM64, Windows x86-64)
Version 1.6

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
      2 / 4 poles (left cells 3 / 1-3, right 4 / 2-4); mono 8 poles and
      stereo 4 poles use the same cells, so one of them is bypassed (as on
      the unit). Low pass, high pass, band pass or notch per channel;
      resonance up to self-oscillation.
    - level and pan of the mono channel and level of the stereo channel
      through further SSM2164, summing amps.
    - phaser (as read from the schematic scan): summing amp IC16A (input, and
      a fixed positive feedback from the phaser output through a 219 Hz high
      pass, 22k / 47k), four all-pass stages with NJM13700 (27k / 1k / 27k
      divider, 3300 pF, tanh transfer of the OTA, base current of the
      Darlington buffers), mix of dry (27k, taken after IC16A) and
      phase-shifted signal (47k) into 18k; an analog switch selects the
      phaser output or the plain input. Control current from the DAC through
      IC21 and 22k, linear in the DAC voltage (all-pass 346 Hz ... 2.06 kHz),
      with the 10 uF capacitor C178 on the control line.
    - distortion: gain about 21 (4.7k / 100k; the 100k is not clearly legible
      in the scan), 10 uF and 2.2k in series, two diodes 1SS133 to ground with
      0.015 uF, VCA for DISTORTION OUTPUT.
    - output EQ of the operation board (Baxandall: 3.3k, 0.1 uF, 10k lin,
      1.8k, 8.2 nF; 1k in front from the main board), MAIN VOLUME and the
      output amplifier (1 + 47k / 8.2k).
  Every filter cell is discretised exactly for each control tick of the
  firmware (matrix exponential, input linear between samples), at four
  times (parameter Quality, default since 1.6) or twice the sample rate (at
  most about 200 kHz inside; the interface shows when 4x runs as 2x). "Akai" is a trademark of
  its owner; this plugin is independent. Details: docs/mfc42/SCHALTPLAN.md
  in the repository.

  Checked (engine/tests/mfc42test.cpp):
    - cell model against a netlist of the schematic values (op-amps, VCAs
      as controlled current sources): equal within 6e-5 (relative)
    - cutoff and Q against the formula of the ideal state-variable filter:
      exact
    - time-domain cell against its small-signal response: within 0.25 dB up
      to 5 kHz at 96 kHz; the error falls with the square of the sample time
    - self-oscillation at high RESONANCE, pitch = cutoff (at most 0.12 % off
      up to 20 kHz)
    - EQ in the middle -2.5 / -3.1 / -3.5 dB at 50 Hz / 1 kHz / 10 kHz (the
      1k in front tilts it slightly), LOW +9.1 / -10.9 dB at 50 Hz, HIGH
      +9.4 / -10.4 dB at 10 kHz
    - phaser small signal against the formula of the circuit within 0.1 dB
      (notches at 0.41 and 2.41 x the all-pass frequency, -9.3 / -10.8 dB);
      large signal against the same computation with the loop fully solved:
      -51 ... -78 dB
    - 300 random settings with a 0 dBFS input: finite, output within the
      op-amp limit (behind the output coupling capacitor at most twice that)

  Estimated (the firmware sits in the mask ROM of the CPU and is not
  available; to be replaced by measurements, docs/mfc42/MESSPLAN.md):
    - CUTOFF 0 ... 127 -> 20 Hz ... 20 kHz (logarithmic); RESONANCE
      0 ... 127 -> 0 ... -76 dB at the resonance VCA (the full range of the
      12-bit DAC, 0 ... 2.5 V), quadratic over the travel; LEVEL and
      DISTORTION OUTPUT with gain = travel squared; PAN linear (-6 dB each
      side in the middle; since 1.6, the service manual's test mode 2-3
      points to it)
    - LFO rate 0.05 ... 20 Hz, envelope times 2 ms ... 5 s, phaser LFO
      0.05 ... 10 Hz (a triangle over the DAC range); control tick 1 kHz;
      the control voltages glide to each new value within one tick (since
      1.4; on the unit CUTOFF sweeps smoothly according to an owner)
    - lag of the op-amps (like a 1 MHz low pass per integrator); it decides
      from which RESONANCE a cell oscillates on its own. At low cutoff
      frequencies the oscillation builds up slowly.
    - op-amp output limit +-8 V (supplies +-9 V, NJM4558 data sheet; soft
      from 7.2 V), diodes like 1N4148, noise of the SSM2164 from its data
      sheet (-94 dBu), INPUT and MAIN VOLUME taper "A" (two straight lines,
      15 % at the middle)

  Differences from the unit:
    - no MIDI: CLOCK "Host tempo" follows the tempo and song position of the
      host instead of MIDI clock; the automatable parameter "Trigger"
      replaces note-on as envelope trigger.
    - no phono input stage.

Parameters
  Mono and stereo channel: Cutoff, Resonance, Level (0 ... 127 as on the
  unit, continuous), Mono pan, Poles (Off / 2 / 4 / 8, stereo Off / 2 / 4), Filter type
  (Low pass / High pass / Band pass / Notch), Link (stereo cutoff follows
  the mono cutoff), Invert cutoff (with link: mirrored), Mono input and Stereo
  input (0 ... 10, analog pots).
  Groove modulator: Modulation (Off / LFO / Envelope), LFO wave (Triangle /
  Square / Sawtooth / Random), Destination (Mono / Stereo channel),
  Modulate cutoff, Modulate resonance, Depth (64 = none, below inverted),
  Rate (free clock), L-R phase (0 ... 180 degrees between the stereo sides,
  LFO only), Attack, Decay, Sustain, Release, Trigger, Clock (Rate (free) /
  Tempo (BPM, tap) / Host tempo), Tempo (30 ... 300 BPM, whole BPM), Beat
  (2/1 ... 1/16), Triplet.
  Effects and output: Phaser, Phaser speed, Phaser depth, Distortion,
  Distortion output, EQ high, EQ low, Main volume (0 ... 10).
  Model: Input routing (Stereo channel / Mono channel (L+R)/2 / Both
  channels), Level: 0 dBFS = dBu at the inputs (0 ... 30, default +16),
  Output level (-24 ... +24 dB), Quality (2x / 4x oversampling, default 4x;
  settings saved before Quality existed load as 2x), Bypass (host bypass:
  the input delayed by the latency, 5 ms crossfade).
  Values can be typed in the units shown: "500 Hz" or "1.2 kHz" for cutoff,
  "100 ms" or "1.5 s" for attack/decay/release, "2 Hz" for rate and phaser
  speed, "-6 dB" for levels, "90 deg" for L-R phase, "4" for the beat 1/4; a
  bare number is the knob value.
  With the filters, modulation and effects off, the EQ in the middle and
  MAIN VOLUME at 6 the plugin passes the signal at about unity gain. The
  output uses the same LEVEL reference as the input, so with a low LEVEL a
  fully driven output goes above 0 dBFS (LEVEL +4 dBu: up to about
  +13 dBFS at the +-8 V limit); the plugin computes in floating point, lower
  OUTPUT or MAIN VOLUME if the next stage clips.

User interface
  Own panel design (no photo, no logo, not a copy of the Akai panel):
  knobs, buttons with red lamps, a tempo display, the MOD lamp (modulation
  value times DEPTH), TAP lamp (beat) and PEAK lamp (output limit). Pole
  buttons: press again = channel off. WAVE and CLOCK step through their
  settings, TAP measures the tempo from the last two taps (and switches
  CLOCK to BPM), turning RATE switches CLOCK to the free rate, TRIGGER fires
  the envelope while held. Knobs: drag vertically, mouse wheel (two steps
  of 0 ... 127), double-click = default. Below the panel: drive of the
  input, filter cells and summing amps, of the phaser OTAs and of the
  output amplifier (bars up to 120 %, mark at 100 % = limit), the state as
  text, LEVEL and OUTPUT, and the
  frequency response of the filter channel with the EQ (small signal,
  without modulation). Window resizable. Needs libcairo2 and libX11.

Latency and CPU
  64 samples (oversampling filter), at all settings, also with Quality 4x.
  About 7 % of one core at 48 kHz with the default setting (4x), about 45 %
  with all four cells, LFO, phaser and distortion (2x: about half). After
  2 s of silence at the input the plugin goes idle once its output has
  decayed or is only the steady noise floor of the model (since 1.6 also
  with DISTORTION or LEVEL 0 dBu, where that floor lay just above the old
  threshold), but not while a filter oscillates by itself; the LFO keeps
  running. Any parameter change wakes it.

Changes
  1.6  Result of an independent review of every assembly against the schematic
       scan, the service manual and the owner's manual:
       - ENVELOPE (cyclic) now runs attack, decay to the SUSTAIN level and then
         release (owner's manual p. 10); until 1.5 the sustain level was 0 and
         S and R had no effect.
       - A TRIGGER shorter than one firmware tick (MIDI note, automation pulse)
         runs a full pass; before, the envelope stayed at 0. Switching the
         modulation off clears the envelope.
       - PAN linear (-6 dB each side in the middle) instead of constant power,
         after the service manual's test mode 2-3 (MONO jack -10 +- 2 dBs; the
         old law gave -5.6 dBs, the new one -8.6 dBs).
       - Level VCAs, LEVEL and INPUT ROUTING glide instead of stepping every
         1 ms (no zipper noise, no click on jumps).
       - MAIN VOLUME and the output amplifier IC2 with its limit run at the
         oversampled rate (the clipping aliased at -32.5 dB before); INPUT
         and MAIN taper "A" made of two straight lines (MAIN 6 is 3 dB louder).
       - Op-amp limit +-8 V soft from 7.2 V (NJM4558 data sheet; was 7.5 V
         soft from 6 V, 0.9 % THD already at the +16 dBu maximum input).
       - Phaser control path after the scan: current linear in the DAC
         voltage through IC21 (346 Hz ... 2.06 kHz), C178 makes it sluggish
         at the low end; base current of the buffers; OTA current from the
         exact curve (at most its control current).
       - Band pass with the sign of the hardware (heard in BOTH when the
         channels have an unequal number of band-pass cells); stereo 4 poles
         in the hardware order (cells 1 -> 3 and 2 -> 4).
       - Coupling capacitors at the inputs (0.34 Hz) and outputs (0.16 Hz).
       - Sawtooth falls, as drawn on the panel; host tempo is no longer
         clamped to 30 ... 300 BPM; tempo in whole BPM; TAP from the last two
         taps; turning RATE switches to the free clock.
       - PHASER and DISTORTION fade out and in one after the other (the old
         simultaneous crossfade partly cancelled, the paths have opposite
         polarity).
       - Quality 4x is the default (cleaner distortion and highs); the
         interface shows when 4x runs as 2x above 88.2 kHz.
       - Plugin: values typed in the shown units, Bypass parameter, state
         lines with spaces accepted, no lock in the audio thread, EQ and
         Quality switching without memory allocation, idle also at the
         model's noise floor; the interface redraws only the meters when
         nothing else changed.
       - Still estimates, listed in docs/mfc42/MESSPLAN.md (points 2, 4-8, 10,
         13, 14 and the optional ones).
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
