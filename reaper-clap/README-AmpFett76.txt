AmpFett 76 (after UREI 1176LN) - CLAP and VST3 plugin for REAPER and other hosts (Linux x86-64 and ARM64, Windows x86-64)
Version 1.9

Two formats, one engine
  AmpFett_76.clap and AmpFett_76.vst3 contain the same code and sound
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
  mkdir -p ~/.clap && cp AmpFett_76.clap ~/.clap/
  In REAPER: Options > Preferences > Plug-ins > CLAP: add ~/.clap to the
  path if it is not there and press "Re-scan". The plugin then appears in
  the FX browser under CLAP as "AmpFett 76 (after UREI 1176LN)".

Installation (VST3)
  mkdir -p ~/.vst3 && cp -r AmpFett_76.vst3 ~/.vst3/
  (AmpFett_76.vst3 is a folder - copy it as a whole.) Then "Re-scan".

What it is
  The FET compressor/limiter UREI 1176LN, computed in the time domain part
  by part from the schematic (the revision with op-amp input and class AB
  output stage): input stage, INPUT pot, the FET as a variable resistor with
  its distortion-cancelling gate network, preamplifier, OUTPUT pot, output
  amplifier; side chain with both ratio ladders, gain reduction amplifier,
  full-wave rectifier, ATTACK and RELEASE. It is a feedback compressor like
  the unit: the side chain listens to the preamplifier output.
  On top of that four extensions modelled on the Origin Effects Cali76
  (own design - no schematic of the Cali76 is public): continuously
  variable ratio, DRY, a high-pass filter in the side chain, and a second
  stage in series ("stacked").
  "UREI", "1176", "Universal Audio", "Origin Effects" and "Cali76" are
  trademarks of their owners; this plugin is independent.

Parameters
  On the panel (as on the unit):
    Input, Output (0 ... 10)
    Attack (0 = off: no gain reduction; 1 slow ... 7 fast)
    Release (1 slow ... 7 fast)
    Ratio: 4:1, 8:1, 12:1, 20:1, all buttons, variable
    Meter: GR, +8, +4, Off (the needle shows gain reduction, or the output
      level with 0 VU = +8 / +4 dBu)
  Model strip:
    Variable ratio (4 ... 20:1; the tap slides along both ratio ladders and
      equals the buttons at 4, 8, 12 and 20)
    Dry (0 ... 10: input signal mixed to the output, parallel compression)
    Sidechain HPF on/off and frequency (20 ... 600 Hz, 2nd order)
    Stack on/off: a second, identical stage behind the first; Thru (its
      input), Attack 2, Release 2, Output 2. Ratio and HPF are shared.
    Input level (mV peak) and Input reference: the plugin converts the
      signal into volts. With "Peak of your playing (auto)" the loudest
      peak it has heard corresponds to the chosen voltage (default 3 V, studio
      line level; 300 mV until 1.1);
      click the line under the INPUT knob of the strip to forget the peak.
      With the fixed reference 0 dBFS corresponds to that voltage. The
      output is converted back by the same factor, so unity gain through
      the circuit is unity gain in the DAW.
    Output level (dB): plain gain after the circuit.
    Pot taper of INPUT and OUTPUT (log 15 % as in the unit, log 10 %,
      linear).
  Defaults (since 1.2): Input 2, Output 9, Attack 4, Release 4, 4:1, meter
  GR, all extensions off, 3 V. With these a bass track gets about 11 dB of
  gain reduction at roughly unchanged level. As on the unit with studio
  levels, INPUT is used in its lower third; every step up adds a few dB of
  gain reduction (3: about 15 dB, 5: about 21 dB).

User interface
  Own panel design (no photo, no logo): knobs to turn (drag vertically,
  mouse wheel, double-click = default), RATIO and METER buttons to click
  (pressed: dark with a yellow edge), VU meter. Below the panel the model
  strip with the extensions, a ten-LED gain reduction display per stage
  (2 dB per LED) and the gain reduction of the last four seconds.
  Window resizable. Needs libcairo2 and libX11.

How close it is
  Checked against the schematic and the Universal Audio manual in
  engine/tests/u76test.cpp:
    DC voltages at 25 test points of the schematic: within 0.1 to 0.3 V
      (output amplifier +0.45 V)
    "Q" bias: 1.0 dB attenuation of the FET at rest (adjusted that way)
    Frequency response 20 Hz ... 20 kHz: +0 / -0.35 dB (manual: +-1 dB)
    Ratios with a steady tone: 3.4 / 7.1 / 11.4 / 21.2 for 4 / 8 / 12 / 20;
      all buttons about 12:1 with a shifted operating point
    Release at the hold capacitor: 55 ms ... 0.9 s (manual: 50 ms ... 1.1 s)
    Attack at the hold capacitor: 0.15 ... 0.27 ms (fast), 1.8 ... 3.2 ms
      (slow), depending on how far the signal is above threshold (manual:
      20 ... 800 us, no measuring condition given)
    Distortion at 20 dB gain reduction: 0.1 ... 0.2 %
  Things to know:
    - Maximum gain is 36.7 dB. The 45 dB of the data sheet belong to the
      revisions with input transformer; this revision's input stage has
      gain 1.
    - The gate of the FET receives half of the control voltage at once and
      the rest with a time constant of about one second (R7, R9, C5 in the
      schematic). After short peaks the gain recovers quickly, after long
      compression more slowly, and a steady tone settles over a few
      seconds. This follows from the schematic; it was not measured on a
      unit.
    - After switching the ratio the circuit needs one to two seconds until
      the hold capacitor has settled, like the unit. After a pause (FX
      off and on, transport restart) the plugin starts from the settled
      state for the current settings.
  Assumed (not in the schematic): semiconductor data from data sheets
  (BF245A: pinch-off -2 V, 4 mA), forward curve of the FD333 rectifier
  diodes like a 1N4148 with 0.1 nA leakage (data sheet: at most 3 nA at
  125 V), supply as DC voltages +30.3 V and -10 V, ideal output transformer
  (1:1, 10 kOhm load), DIST trimmer at center, the network "T+C" not fitted
  (factory selected, no value given). No unit was measured.
  The extensions are an own design: the high-pass filter sits between the
  preamplifier and the ratio ladder (buffer, 2nd-order Sallen-Key, buffer),
  so the ladder and its load stay as drawn.

CPU and latency
  The whole circuit is solved in every sample, without oversampling and
  without latency. About 15 to 25 % of one core per channel at 48 kHz, twice
  that with the second stage, twice that again at 96 kHz. Stereo tracks are
  computed as two independent channels (no stereo link). Aliasing: mirrored
  harmonics of a 7 kHz tone stay below -60 dB, with all buttons and the
  fastest times below -54 dB. After 2 s of silence at the input the plugin
  goes idle.

Changes
  1.9  No crash when a host passes an input port with no channels (a pathological case);
       sound unchanged.
  1.8  Values typed into the host in its units are read back correctly, and
       the values derived in the parameter text (dBu, Hz, decay at other
       frequencies) are computed from the shown value. After loading a
       project the plugin tells the host that its values changed (CLAP:
       params rescan; VST3: kParamValuesChanged); an empty state is
       rejected. Linux: built hardened (BIND_NOW, RELRO, _FORTIFY_SOURCE,
       stack protector) and stripped; the CLAP file exports only clap_entry
       (until now also about 900 symbols of its built-in libstdc++); the
       VST3 bundle carries Contents/Resources/moduleinfo.json; also for
       Linux ARM64 (Debian package and archive). Checked with Steinberg's
       VST3 validator, pluginval and clap-validator. Sound unchanged.
  1.7  Parameter values that are not finite numbers (NaN, infinity), sent by
       a host or a script, are now ignored; before, they set the control to
       its maximum. Sound unchanged.
  1.6  Windows version (VST3 and CLAP with the same front panel, installer and
       ZIP). Project state and values typed into the host no longer depend on
       the number format of the system (decimal comma). Windows: the window
       follows a change of the display scaling while it is open, and the mouse
       wheel also works when Windows sends it to the focused window. Packages
       now include the GPL licence text (LICENSE.txt). Sound unchanged.
  1.5  The lettering "MODEL (not on the unit)" in the header line of the model
       strip is gone; it now reads "CALI76 EXTENSIONS" and the plugin
       version. Sound unchanged.
  1.4  The value popup at the knobs is gone (it appeared while turning a
       knob or with the mouse over a control); with it the switch VALUE POPUP
       in the header line of the model strip. Sound unchanged.
  1.3  The INPUT value is also shown in dBu, as the rms level of a sine
       with this peak (0 dBu = 0.775 V rms; 3162 mV = +9.2 dBu). Range and
       sound unchanged.
  1.2  Input level default 3 V instead of 300 mV, defaults Input 2 and
       Output 9. The unit is a studio device for line level (+4 dBu nominal,
       threshold -30 ... -24 dBu at full INPUT according to the data sheet).
       With the instrument level of the amp plugins it was driven about
       20 dB too low, so gain reduction only became audible at extreme
       settings. The circuit itself is unchanged: thresholds referred to the
       output match the data sheet (20:1: +9.9 dBu, data sheet +10 dBm).
       Projects saved earlier keep their values.
  1.1  VALUE POPUP ON / OFF in the header line of the model strip switches
       the value display at the knobs. Stored for all tonestack plugins of
       this user (Linux: ~/.config/tonestack/ui.conf, macOS: ~/Library/
       Application Support/tonestack/ui.conf), not per project.
  1.0  First version.
