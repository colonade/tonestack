AmpFett SVT-3PRO Bass Amp - CLAP and VST3 plugin for REAPER and other hosts (Linux x86-64 and ARM64, Windows x86-64)
Version 1.3

Two formats, one engine
  AmpFett_SVT3PRO.clap and AmpFett_SVT3PRO.vst3 contain the same code and
  sound identical. Use whichever your DAW prefers. CLAP is the native
  format, the VST3 is built from it with clap-wrapper (free-audio, MIT) and
  the VST3 SDK 3.8 (Steinberg, MIT). A project saved with one format does
  not load its settings into the other.
  Third-party licenses: THIRD-PARTY-LICENSES.txt.

Updating
  Close REAPER first. Copying a new .clap over the file a running REAPER has
  loaded makes REAPER crash (at once or a while later). scripts/update-
  tonestack.sh refuses to run while REAPER is open and never overwrites a
  plugin file in place.

Installation (CLAP)
  mkdir -p ~/.clap && cp AmpFett_SVT3PRO.clap ~/.clap/
  In REAPER: Options > Preferences > Plug-ins > CLAP: add ~/.clap to the
  path if it is not there and press "Re-scan". The plugin then appears in
  the FX browser under CLAP as "AmpFett SVT-3PRO Bass Amp".

Installation (VST3)
  mkdir -p ~/.vst3 && cp -r AmpFett_SVT3PRO.vst3 ~/.vst3/
  (AmpFett_SVT3PRO.vst3 is a folder - copy it as a whole.) Then "Re-scan".

What it is
  AmpFett SVT-3PRO is a rebuild of the Ampeg SVT-3PRO, the 450 W hybrid
  bass head (tube preamp and tube voltage amplifier, MOSFET output stage),
  after the factory schematics: preamp 07S534-XX Rev. B (three sheets:
  tubes and tone controls, EQ switching / effects loop / MASTER, graphic
  EQ), power amp 07S426-01 Rev. 15 (power amp, power supply), the parts
  list of 2006 (pot tapers) and the factory test specifications. Solved
  sample by sample with the nodal DK method like the other tonestack amps,
  in four parts (preamp up to the graphic EQ input, graphic EQ, summing
  amplifier IC2B, power amp from FX RETURN to the speaker jack):
    - input with the -15 dB pad, V1A (12AX7), GAIN (50 k log), V1B (12AX7)
      with BRIGHT (cathode bypass), ULTRA LO (bridged-T network), V2A
      (12AX7) with ULTRA HI
    - the passive BASS / TREBLE stack (1 M log), V2B - V3A - V3B (12AX7)
      with the feedback from the output of V3B, MIDRANGE (50 k) with the
      tapped inductor L1 (100 / 300 / 800 mH) and FREQUENCY 220, 450,
      800 Hz, 1.6 and 3 kHz
    - the graphic EQ (TL07x op-amps): input filter IC2A, nine gyrator bands
      33 Hz ... 9 kHz (sliders with center detent), LEVEL, and the summing
      amplifier IC2B; GRAPHIC EQ off takes the path through R53 instead
    - FX SEND (soft limit at +-14 V, the op-amp supply is +-16 V), FX
      RETURN, MASTER (50 k log) with the buffers IC2D / IC2C, PREAMP OUT
    - power amp: V1A (12AX7), the cathode follower V1B, the mu-follower V2
      (12AU7); TUBE GAIN sets the plate supply of these three tubes through
      the emitter follower Q1 (TIP-50): about 100 V at 0, 228 V at 5,
      282 V at 10. Lower plate voltage gives less gain and earlier, softer
      clipping
    - the driver with the current sources Q3/Q4, the bias multiplier Q2,
      four IRFP240 and four IRFP9240 as source followers (0.47 ohm each),
      no overall negative feedback; the DC servo IC1; the +-70 V rails
      (2 x 5600 uF) sag with the load
  Checked against the schematic and the factory test specifications
  (engine/tests/svt3test.cpp, svt3pwr.cpp; the schematic was also checked
  with ngspice, docs/svt3pro/):
    - operating points: preamp TP5 / TP6 / TP7 / TP8 139 / 198 / 109 /
      116 V (spec 140 / 200 / 120 / 120 V); power amp TP2 / TP3 / TP4 /
      TP7 157 / 158 / 162 / 282 V (160 / 160 / 165 / 280 V); idle current
      about 22 mA per MOSFET
    - BASS +12.5 / -11.6 dB at 50 Hz (+-12); TREBLE +14.4 / -20.5 dB at
      5 kHz (+14 / -19); BRIGHT +6.7 dB at 2 kHz (+6); ULTRA HI +6.6 dB at
      5 kHz (+6); ULTRA LO +2.6 / -11.5 / +1.5 dB at 50 / 560 / 5000 Hz
      (+2.5 / -12 / +1.5)
    - graphic EQ: bands +-15.1 dB at 33 Hz, +-7.6 ... +-10 dB at the others,
      LEVEL +10.8 / -10.2 dB (+-10); EQ on with all sliders at the detent
      -1.7 dB against EQ off (0 +-2)
    - power amp gain 34.0 dB (33 +-2); output at 5 % / 8 % THD about 44 /
      47 V rms into 4 ohm (at least 41 / 43 V) and 45 / 50 V rms into
      8 ohm (at least 43 / 47 V)
  Known deviations: preamp gain 29.8 dB instead of 26 +-2 dB; MIDRANGE
  +10.9 ... +11.7 / -18.2 ... -19.8 dB instead of +-15 dB (the same
  result in ngspice from the schematic values; the meaning of the mid pot
  taper "50K-30% LINEAR" in the parts list is unclear, see "Midrange pot
  taper").
  Estimated (not in the documents): the internal resistance of the mains
  transformer and rails (1.2 ohm per rail), the losses of L1 (winding
  resistance from a measurement of an original part, 1.7 ohm), the
  current gain of Q1, the MOSFET model (threshold 3 V, the middle of the
  data sheet range, transconductance from the data sheet), the soft limit
  of FX SEND, the speaker (see "Speaker").
  Not computed: MUTE, TUNER OUT, LINE OUT (own board with transformer),
  the current limiters Q5/Q6 (short circuit only), the protection relay
  and the fan. The 12AX7 and 12AU7 models are the ones of the AmpFett
  SVT-CL.

Parameters
  Gain, Bass, Midrange (0 ... 10); Frequency (1: 220 Hz, 2: 450 Hz,
  3: 800 Hz, 4: 1.6 kHz, 5: 3 kHz); Treble, Master, Tube Gain (0 ... 10);
  Bright, -15 dB, Ultra Hi, Ultra Lo, Graphic EQ (Off / On); EQ 33 Hz,
  80 Hz, 150 Hz, 300 Hz, 600 Hz, 900 Hz, 2 kHz, 5 kHz, 9 kHz, EQ Level
  (0 ... 10, 5 = detent); Load (4 ohm / 8 ohm); Instrument level (mV peak,
  1 ... 5000); Output level (-36 ... +24 dB); Input reference (peak of
  your playing / 0 dBFS); Speaker (8x10 sealed, estimated) (Off / On);
  Midrange pot taper (Linear / 30 % at center).
  Knob 10 = clockwise end, slider 10 = top.
  Defaults: all knobs and sliders 5, Tube Gain 10, Frequency 3 (800 Hz),
  all buttons off, 4 ohm, 100 mV, 0 dB, speaker off, linear mid pot.

Midrange pot taper
  The parts list calls the MIDRANGE pot "50K-30% LINEAR". The schematic
  marks it "50KL" (linear). "Linear" (default) computes a linear pot;
  "30 % at center" a pot with 30 % of its resistance at half travel, in
  case the 30 % means that. It changes how the cut and boost are spread
  over the knob travel, not the end values.

User interface
  Front panel drawn after the layout of the amp (no photo, no logo;
  "AmpFett" lettering in Damion, SIL Open Font License): INPUT jack,
  -15 dB and BRIGHT buttons, GAIN, ULTRA HI and ULTRA LO buttons, BASS,
  MIDRANGE, FREQUENCY (five detented positions), TREBLE, MASTER, TUBE
  GAIN, GRAPHIC EQ button and the nine sliders with LEVEL (a pressed
  button lights its LED), and the red PEAK LED below GAIN (see "PEAK LED").
  Knobs: drag vertically, mouse wheel,
  double-click = default. Sliders: drag (snaps to the detent near the middle)
  or mouse wheel; double-click = detent. Below the panel the model
  strip: LOAD (4 / 8 ohm, resistive), SPEAKER (ON / OFF), MID POT (LINEAR
  / 30 %), the DRIVE meters (grid swing of V1A, V1B and V2B, 100 % = grid
  reaches 0 V; FX SEND, 100 % = 14 V; power amp V1A; power into the load,
  mark = 450 W), INPUT (instrument level) and OUTPUT. Below that the
  small-signal frequency response at the operating point (relative to
  1 kHz). Window resizable. Needs libcairo2 and libX11.

Levels
  INPUT sets the peak voltage of your playing at the jack (default 100 mV;
  passive basses about 100-300 mV, active basses up to 1 V and more; see
  "Input level"). The output is the voltage at the speaker jack: 70 V peak
  (the idle rail voltage) = 0 dBFS. 450 W into 4 ohm are 60 V peak
  (-1.3 dBFS), into 8 ohm the same voltage gives half the power. With
  SPEAKER on: the sound pressure of the cabinet, equal at 1 kHz.

Speaker
  SPEAKER adds the same typical 8x10 bass cabinet as in the AmpFett SVT-CL
  (sealed, estimated: -3 dB at 58 Hz and 5 kHz, -10 dB at 40 Hz). It acts
  as a filter on the voltage at the speaker jack (the output stage is a
  source follower with low output impedance); the load in the circuit
  stays resistive (4 or 8 ohm, as selected).

Input level (INPUT)
  INPUT is the peak voltage of your playing at the input jack. The plugin
  remembers the highest input peak it has seen and scales the track so
  that this peak arrives at the amp with the set voltage. The line below
  the INPUT knob shows the remembered peak; it is saved with the project.
  Click the line to forget it (e.g. after a louder or quieter take). With
  "Input reference" set to 0 dBFS, INPUT is the voltage at 0 dBFS of the
  track instead. INPUT goes up to 5000 mV; the value is also shown in dBu
  (rms of a sine with this peak).

PEAK LED
  As on the amp: four taps in the preamp (voltage dividers after V1A, V1B
  and V2A, and after the output TP8) feed a Darlington transistor through
  one diode each; the LED lights when one tap reaches about 1.45 V and is
  fully on about 0.3 V higher (estimated from the forward voltages of the
  MPSA13 and the 1N914 at small currents; not in the documents). Shown is
  the average brightness over 0.1 s, so short peaks flicker. At GAIN 10 a
  1 kHz tone lights it from about 57 mV peak at the input; the preamp is
  still clean there. The owner's manual says to set GAIN so that the LED
  flickers on strong notes. Not modelled: the MUTE switch also lights the
  LED on the amp (there is no MUTE here).

Oversampling and latency
  The amp runs at the host rate (no oversampling, no latency).

CPU
  Measured under Linux on a slow two-core machine (block 256): about 18 %
  of one core at 48 kHz in the default setting, about 36 % with different
  signals left and right (with the same signal on both channels it is
  computed once); about two thirds of the AmpFett SVT-CL on the same
  machine. Twice that at 96 kHz, four times at 192 kHz. The graphic EQ is
  only computed when it is switched on. A moving knob or slider rebuilds
  only the part of the circuit it belongs to (preamp, graphic EQ or power
  amp): while a knob glides, the load rises by about 2-3 % of one core
  (1.0: 6-7 %); an EQ slider with the EQ switched off costs nothing.

1.3
  No crash when a host passes an input port with no channels (a pathological case);
  sound unchanged.

1.2
  - PEAK LED as on the amp (see "PEAK LED").
  - The DRIVE meter "amp V1A" now follows TUBE GAIN: its reference (the
    idle grid bias of V1A, which moves with the tube supply) is computed
    continuously. Before, it was read only at start and on button changes,
    so after a TUBE GAIN change the same signal could show e.g. 60 %
    instead of 8 %. The sound is unchanged (bit-identical output).

1.1
  - No click when the graphic EQ is switched on: while it was off, its
    circuit kept the capacitor voltages from the last time it was on and
    released them on switching on (up to -39 dBFS after a loud note, measured
    in silence). The EQ now starts from rest.
  - Less CPU while knobs move: only the affected part of the circuit is
    rebuilt (see "CPU"). The sound is the same (differences below
    -110 dBFS, from the order of the internal calculation).

1.0
  First release.

Notes
  Built on Ubuntu 24.04 against glibc 2.39 (needs 2.38 or newer).
  AmpFett is a rebuild of the Ampeg SVT-3PRO. Ampeg is a trademark of its
  owner (LOUD / Yamaha Guitar Group); this is an independent circuit
  simulation, not affiliated with or endorsed by them.
