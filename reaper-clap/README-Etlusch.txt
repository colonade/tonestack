Etlusch Phaser (after Haible / Schulte Compact Phasing) - CLAP and VST3 plugin for REAPER and other hosts (Linux x86-64 and ARM64, Windows x86-64)
Version 1.1

Two formats, one engine
  Etlusch.clap and Etlusch.vst3 contain the same code and sound identical.
  Use whichever your DAW prefers. CLAP is the native format, the VST3 is
  built from it with clap-wrapper (free-audio, MIT) and the VST3 SDK 3.8
  (Steinberg, MIT). A project saved with one format does not load its
  settings into the other.
  Third-party licenses: THIRD-PARTY-LICENSES.txt.

Updating
  Close REAPER first. Copying a new .clap over the file a running REAPER has
  loaded makes REAPER crash (at once or a while later). scripts/update-
  tonestack.sh refuses to run while REAPER is open and never overwrites a
  plugin file in place.

Installation (CLAP)
  mkdir -p ~/.clap && cp Etlusch.clap ~/.clap/
  In REAPER: Options > Preferences > Plug-ins > CLAP: add ~/.clap to the
  path if it is not there and press "Re-scan". The plugin then appears in
  the FX browser under CLAP as "Etlusch Phaser (after Haible / Schulte
  Compact Phasing)".

Installation (VST3)
  mkdir -p ~/.vst3 && cp -r Etlusch.vst3 ~/.vst3/
  (Etlusch.vst3 is a folder - copy it as a whole.) Then "Re-scan".

What it is
  A phaser from early-1970s Berlin, the Schulte Compact Phasing A, as
  Juergen Haible rebuilt it in his "JH. Krautrock Phaser" (2008). No
  legible schematic of the original is available; this plugin computes
  Haible's schematic stage by stage:
    - LFO: Schmitt trigger U3 (741) and integrator U4 (741, 1 uF) with the
      network 5.1k / 220 nF / 4.7k / 110 ohm and OSC. PERIOD (50k log, the
      fastest rate at the left stop as on the original): about 39 Hz down to
      0.094 Hz. Switch LFO / MANUAL (Haible's addition): in MANUAL the
      integrator sits at its limit and PHASING/AMPLITUDE sets the lamps.
    - PHASING/AMPLITUDE (50k lin with 4.7k, 10k, 9.1k, 3.6k), LOWLIM trimmer
      (pre-heats the lamps), lamp driver BC550C, 1N4148 diodes with the RANGE
      trimmer, BD239C, two lamps 7 V / 100 mA in series.
    - Lamps as a thermal model (tungsten resistance, radiation, light output),
      eight photocells with slow, asymmetric response: lamp LA2 lights the
      photocells of stages 1, 2, 7, 8, LA1 those of stages 3 to 6 (board
      layout).
    - Input stage U6 with RESO trimmer (R60) and FEEDBACK (50k): the output of
      the second all-pass stage returns through 18k / 680 pF / 18k - negative
      at low and high frequencies, positive where the two stages turn 180
      degrees. Eight all-pass stages (741, 15k / 15k, capacitor and photocell).
    - MODULATION (50k) mixes dry and wet into U7; output dividers 22k / 2.4k.
      Coupling capacitors as in the schematic. The 741s clip softly at +-13 V.
  The signal path runs at twice or (parameter Quality) four times the sample
  rate (at most about 200 kHz inside). Details: docs/etlusch/SCHALTPLAN.md in
  the repository.

  Checked (engine/tests/etluschtest.cpp):
    - small-signal formula against a node network of every part in the signal
      path (741 as gain 1e6, including all coupling capacitors): within
      0.001 dB from 30 Hz to 16 kHz
    - time domain (sine through the engine, MANUAL, lamps settled) against the
      formula: within 0.08 dB at 2x and 4x
    - LFO frequency against the calculation: within 0.04 %
    - depth network against hand calculation; lamp at 7 V: 100.0 mA, thermal
      time constant 50 ms as set
    - self-oscillation threshold (R60 parallel 50k) = R62 + R63, i.e.
      R60 = 128.6 kOhm at FEEDBACK 10: decays below, oscillates (limited) above
    - NaN/Inf input, +26 dBFS input, switching 2x/4x without a click

  Estimated (not in the schematic; to be replaced by measurements):
    - photocells: 1 kOhm at the rated light of the lamp, R ~ light^-0.8,
      300 ohm ... 2 MOhm, brighter in 8 ms, darker in 60 ms, +-12 % spread
    - lamps: 2400 K at 7 V, resistance ~ T^1.2, light ~ T^8.8, thermal time
      constant 50 ms (the second lamp 6 % slower)
    - trimmers: RESO 47 kOhm, LOWLIM 6.2, RANGE 470 ohm (as on a built board);
      all three are parameters
    - all-pass capacitors 22 nF (open in the schematic, 22 nF on a built
      board); selectable 10 ... 47 nF

  Differences from the unit:
    - the unit has one input. Outputs (since 1.1): true stereo (default):
      left and right each run through their own signal path (input stage U6,
      eight all-passes, mix U7), both driven by the same LFO, lamps and
      photocells - like two units on one LFO; or, with one input (left and
      right summed), the mix on both outputs, or as on the unit, L mix and
      R dry.
    - no jacks for rate and depth, no relay bypass (use the host's bypass).

Parameters
  Phasing amplitude, Osc. period, Feedback, Modulation (0 ... 10 like the
  pots; Modulation 0 = dry, 10 = wet only = vibrato, in between phasing),
  Mode (LFO / Manual), Reso trim R60 (10 ... 470 kOhm), Lowlim trim
  (0 ... 10), Range trim R21 (0 ... 1000 ohm), Allpass capacitors (10 / 15 /
  22 / 33 / 47 nF), Outputs (True stereo / Mix on both outputs / As the
  unit: L mix, R dry), Level: 0 dBFS = dBu at the input (-20 ... +20, default 0), Output
  level (-24 ... +24 dB), Quality (2x / 4x oversampling).

User interface
  Own panel design (no photo, no logo, not a copy of the original case):
  the round lamp window glows with the computed lamps, four knobs, the
  LFO/MANUAL switch and the three board trimmers (RESO with a red mark where
  self-oscillation starts at FEEDBACK 10). Knobs: drag vertically, mouse
  wheel, double-click = default. Below the panel: drive of the input stage
  and the mix amplifier, LFO rate and the range of the all-pass frequencies
  now, LEVEL and OUTPUT, QUALITY, ALLPASS C and OUTPUTS, and the frequency
  response from the input to output L at the lamp state now (it moves with
  the LFO). Window resizable. Needs libcairo2 and libX11.

Latency and CPU
  64 samples (oversampling filter), at all settings, also with Quality 4x.
  About 5 % of one core at 48 kHz with true stereo (2x), about 3 % with one
  input; 4x about 1.7 times as much. After 2 s of
  silence at the input (and a silent output) the plugin goes idle; LFO and
  lamps keep running. Any parameter change wakes it.

Changes
  1.1  True stereo (feedback from a user: the output was mono): new default
       for Outputs. Left and right each have their own signal path; LFO, lamps
       and photocells are shared. With the same signal on both inputs the
       result is bit-identical to one input. Switching Outputs while playing
       cross-fades over 10 ms. The other two settings sound exactly as in 1.0.
  1.0  First version.
