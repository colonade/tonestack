Lametta B100-III Bass Amp - CLAP and VST3 plugin for REAPER and other hosts (Linux x86-64 and ARM64, Windows x86-64)
Version 1.16

Two formats, one engine
  Lametta_B100III.clap and Lametta_B100III.vst3 contain the same code and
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
  mkdir -p ~/.clap && cp Lametta_B100III.clap ~/.clap/
  In REAPER: Options > Preferences > Plug-ins > CLAP: add ~/.clap to the
  path if it is not there and press "Re-scan". The plugin then appears in
  the FX browser under CLAP as "Lametta B100-III Bass Amp".

Installation (VST3)
  mkdir -p ~/.vst3 && cp -r Lametta_B100III.vst3 ~/.vst3/
  (Lametta_B100III.vst3 is a folder - copy it as a whole.) Then "Re-scan".

What it is
  Lametta B100-III is a rebuild of the Yamaha B100-112III / B100-115III bass amplifier after the
  service manual (1984: schematic, specifications) and the owner's manual.
  The whole preamp is solved sample by sample as one circuit (nodal DK
  method, like the other tonestack amps), from the input jack to the gate
  of the power amp's input FET:
    - input stage IC101 1/2 (NJM2041, gain 11, double diode D101 between
      its inputs), VOLUME (25 k log) and the buffer IC101 2/2 (gain 2)
    - the active tone control IC103 1/2: TREBLE, MIDDLE and BASS (20 k,
      linear) between the two op-amp inputs, center = flat; TREBLE a shelf
      with 1 k + 0.22 uF, MIDDLE and BASS series resonances with the
      transistor gyrators Tr103 / Tr104 (about 314 Hz and 92 Hz), about
      +-11 to 12 dB each
    - two fully parametric EQs (identical apart from one resistor): a
      summing pair with the LEVEL pot between its summing points, a state-
      variable filter (FREQUENCY: 50 k tandem pot, 0.068 uF; Q: 25 k log
      rheostat against 4.7 k), the band-pass amplifier, PRESET LEVEL (the
      volume of the engaged EQ, +-10 dB) and the switching transistors
      Tr105 / Tr107 (2SC2878) that the footswitch drives
    - the output network over PRE AMP OUT / POWER AMP IN and its loads
      (BAL OUTPUT LEVEL at center, headphone and crossover branches)
  Op-amps are modelled as voltage-controlled sources with finite gain,
  output resistance and supply clamps (+-13.5 V), so hard clipping of a
  stage sounds like the real thing. The power amp is a linear block with
  the shape of its feedback network (330 k against 1 k + 10 uF, DC servo
  IC113: high-pass at 1.6 Hz and 16 Hz) and a soft clip at its limit
  (100 W into 8 ohm at 10 % THD = 40 V peak; knee 37 V, limit 44 V).
  No speaker (no data for the JA3812 woofer could be found), no crossover,
  no balanced output, no headphone amplifier.
  Checked against the specifications (engine/tests/b3test.cpp):
  INPUT -> PRE AMP OUT 20 dB (computed 19.9 dB from the schematic values,
  without any adjustment); LEVEL +-15 dB (+-15.4); FREQUENCY 50 Hz ...
  2.5 kHz (52 Hz ... 2.3 kHz - the pot does not quite reach the panel's
  2.5K mark); Q 0.35 ... 3.0 (0.34 ... 2.1, see below); PRESET LEVEL
  +-10 dB (+-10.1).
  Known deviations: Q only reaches 2.1 instead of 3.0 with the schematic
  values (the ratio of broadest to narrowest Q is fixed at 6.3 by the 25 k
  Q pot against 4.7 k; the broad end matches). The power amp has 332 x
  (50.4 dB) after the schematic, the specification says 41 dB, and the
  input sensitivity (POWER AMP IN 245 mV for 100 W) fits 41 dB too; the
  model uses 41 dB with the shape of the feedback network. INPUT -> SPEAKER
  OUT then is 60.8 dB (specification 64 dB; with the schematic's power amp
  it would be 70 dB - the specification is not consistent in itself).
  Estimated (not in the manual): the D101 diode model, the current gain of
  the gyrator transistors (300), the op-amp limits, open-loop gain and
  output resistance, the knee of the power amp, the log taper of the A pots
  (15 % at center), the G pots as linear, the BAL OUTPUT LEVEL position
  (center, as in the owner's manual), the source impedance (1 kohm). From
  the data sheet: on-resistance of the 2SC2878 switches (1 ohm typ.).

Parameters
  Volume (0 ... 10); Treble, Middle, Bass (-5 ... +5, 0 = flat);
  EQ 1 and EQ 2: Level (-5 ... +5, 0 = flat), Q (0 = broad ... 10 =
  narrow), Frequency (0 ... 10 after the panel scale: 50 Hz, 100 at 2.9,
  250 at 5, 500 at 7.1, 2.5 kHz at 10; the pot ends at about 2.3 kHz),
  Preset level (-5 ... +5, 0 = same volume as with the EQ off), On (the
  footswitch: On / Off); Power amp (clipping / linear); Instrument level;
  Input reference (auto / 0 dBFS);
  Oversampling (2x, 4x); Output level; Pot taper (log 15 % / log 10 % /
  linear; the A pots: volume and Q).
  Knob 10 = clockwise end.
  Defaults: volume 5, all other knobs at center, both EQs on, power amp
  clipping, 100 mV, 2x, 0 dB.

User interface
  Front panel drawn after the drawing in the service manual, in the colours
  of the real amp (black panel, black knobs with green, grey-violet, cream
  and red caps, red EQ lamps; no photo, no logo): knobs to turn (drag vertically, mouse wheel, double-click =
  center), the indicator lamp of each PARAMETRIC EQ field as a click target
  to switch that EQ on (red) or off - on the amp this is done with the
  footswitch. The three CROSSOVER knobs only feed the LPF/HPF OUTPUT jacks
  for external power amps and are dimmed. Below the panel the model strip:
  OVERSAMPLING, POWER AMP (CLIP / LINEAR), POT TAPER, the
  DRIVE meters (input stage, volume + tone stages, EQ 1, EQ 2 relative to
  their limits, 100 % = clipping; output power into 8 ohm, mark = 100 W),
  INPUT (instrument level) and OUTPUT. Below that the small-signal frequency
  response at the operating point (relative to 1 kHz; dashed: volume 5,
  tone and EQ flat). Window resizable. Needs libcairo2 and libX11.

Levels
  INPUT sets the peak voltage of your playing at the jack (see "Input
  level" below) (default 100 mV; passive basses about 100-300 mV, active basses up
  to 1 V and more). The output is the voltage at the speaker terminals,
  50 V peak = 0 dBFS (100 W into 8 ohm is 40 V peak).

Oversampling and latency
  2x (default) or 4x. There is no 1x: at 44.1/48 kHz the solver
  occasionally finds no solution when an EQ is driven into hard clipping
  (two clipping op-amps in one loop), so the circuit always runs at 88 kHz
  or more. 4x further reduces aliasing when the op-amps clip hard and costs
  twice the CPU of 2x. Changing it prepares a new engine in the background
  (the amp settles first) and switches over after a moment ("switching ..."
  on the toggle). The reported latency is always 31 samples (the
  oversampling filters).

CPU
  About a fifth to a third of one core at 48 kHz and 2x on a typical desktop
  (1.2: about 38 % less than before)
  (the whole preamp with both EQs is solved every sample); stereo with
  different left and right signals doubles that. With the same signal on
  both channels it is computed once. After 2 s of silence at the input the
  plugin goes idle.

Input level (INPUT, since 1.4)
  INPUT is the peak voltage of your playing at the input jack. The plugin
  remembers the highest input peak it has seen and scales the track so
  that this peak arrives at the amp with the set voltage: a track that
  peaks at -12 dBFS and one that peaks at -3 dBFS drive the amp the same.
  The line below the INPUT knob shows the remembered peak ("at your peak
  (-11.7 dBFS)"); it is saved with the project, so the project sounds the
  same when opened again and when rendered. Click the line to forget it
  (e.g. after a louder or quieter take). It only grows: until the loudest
  note has been played once, earlier notes get more level; while it grows
  during the very first loud note, that note's rising edge is limited to
  the set voltage. Below -40 dBFS nothing is raised further.
  Typical values: passive bass about 100-200 mV on a hard attack, active
  bass up to 1 V; single-coil guitar about 100-200 mV, humbucker or active
  pickups up to 1 V. Default 100 mV.
  INPUT goes up to 5000 mV (until the versions of November 2026: 1000 mV),
  enough for active instruments and for driving the first stage hot. The
  value is also shown in dBu, as the rms level of a sine with this peak
  (0 dBu = 0.775 V rms): 100 mV = -20.8 dBu, 1000 mV = -0.8 dBu,
  5000 mV = +13.2 dBu. The convention of audio interfaces (0 dBFS = about
  1 V) plays no role here: the track only supplies numbers, INPUT sets the
  voltage at the amp.
  Projects saved with an earlier version keep the old meaning (INPUT = the
  voltage at 0 dBFS of the track) and sound as before; the line then reads
  "at 0 dBFS (old)", a click switches to the new behaviour (parameter
  "Input reference").

1.16
  No crash when a host passes an input port with no channels (a pathological case);
  sound unchanged.

1.15
  Values typed into the host in its units are read back correctly, and the
  values derived in the parameter text (dBu, Hz, decay at other
  frequencies) are computed from the shown value. After loading a project
  the plugin tells the host that its values changed (CLAP: params rescan;
  VST3: kParamValuesChanged); an empty state is rejected. Linux: built
  hardened (BIND_NOW, RELRO, _FORTIFY_SOURCE, stack protector) and
  stripped; the CLAP file exports only clap_entry (until now also about
  900 symbols of its built-in libstdc++); the VST3 bundle carries
  Contents/Resources/moduleinfo.json; also for Linux ARM64 (Debian package
  and archive). Checked with Steinberg's VST3 validator, pluginval and
  clap-validator. Sound unchanged.

1.14
  Parameter values that are not finite numbers (NaN, infinity), sent by a
  host or a script, are now ignored; before, they set the control to its
  maximum. Sound unchanged.

1.13
  Windows version (VST3 and CLAP with the same front panel, installer and
  ZIP). Project state and values typed into the host no longer depend on the
  number format of the system (decimal comma). Windows: the window follows a
  change of the display scaling while it is open, and the mouse wheel also
  works when Windows sends it to the focused window. Packages now include
  the GPL licence text (LICENSE.txt). Sound unchanged.

1.12
  The lettering "MODEL (not on the amp)" in the header line of the model
  strip is gone; the plugin version stays there. Sound unchanged.

1.11
  The value popup at the knobs is gone (it appeared while turning a knob
  or with the mouse over a control); with it the switch VALUE POPUP in the
  header line of the model strip. Sound unchanged.

1.10
  Fixed: a double-click on INPUT set 292 mV instead of the default
  100 mV (since 1.9). Sound unchanged.

1.9
  INPUT goes up to 5000 mV peak (was 1000 mV), for active instruments and
  for driving the first stage hot; the value is also shown in dBu (see the
  paragraph on INPUT). The knob covers the new range, so 100 mV now sits a bit
  further left. Saved projects keep their value, and the sound at the
  same INPUT value is unchanged (bit-identical). VST3 only: hosts store
  automation as a fraction of the parameter range, so INPUT automation
  recorded with an earlier version plays back at a different voltage;
  redraw it if you used it.

1.6
  - Turning knobs costs less CPU: when only resistor values change (pots),
    the circuit matrix is updated with rank-one corrections instead of being
    inverted again; a full inversion every 16 updates keeps the rounding in
    check. Load while turning three knobs: about 0.39 -> 0.26 of a core (2x,
    block 128). Sound with fixed settings bit-identical; while turning the
    difference to a full inversion is below -80 dB.
  - Switches no longer click: the two EQ on/off footswitches and the pot
    taper used to switch the circuit from one sample to the next, which made
    the output jump. Now the output fades out over 3 ms, the switch happens
    in the silent spot, and after the plugin latency (31 samples) it fades
    in over 4 ms. Measured with a sine: the click is down from up to -2 dB
    to about -75 dB.

1.5
  - No more dropout and click when the circuit is switched (oversampling):
    the old circuit fades out over 3 ms, the new one fades in, and the old
    one is freed outside the audio thread. Before, the switch could take
    long enough for a dropout at small buffers (128 samples) and the output
    jumped.
  - Restart after a pause (Play, FX switched on) costs about a third less
    time in its first block: only the left-channel amp is set up, the right
    one is copied from it when the channels differ.

1.4
  - INPUT now means the peak voltage of your playing: the plugin remembers
    the highest input peak and scales to it (see "Input level"). Before, it
    was the voltage at 0 dBFS of the track, so a track peaking at -12 dBFS
    reached the amp with only a quarter of the set voltage. Old projects
    keep the old behaviour and sound bit-identical.

1.3
  - Rebuilt with the shared solver code of the SVT-CL 1.4 (matrix of the
    Newton step built per device block). Sound bit-identical to 1.2.

1.2
  - Faster solver (dense matrix products): about 38 % less CPU, helps
    against dropouts (crackles on every note) with small audio buffers.
    Sound unchanged apart from rounding (difference below -175 dB).
  - Fixed: after inserting or enabling the plugin on a record-armed track
    it stayed silent for live input (meters dead) until Play was pressed
    once. The idle mode after silence is now internal only; the plugin no
    longer asks the host to stop calling it.

1.1
  - Front panel in the colours of the real amp (after a photo of the
    panel): black panel with light print, coloured knob caps, red EQ
    lamps. Sound unchanged (bit-identical to 1.0).

1.0
  - First release. No speaker.

VALUE POPUP (removed in 1.11)
  The value popup at the knobs and its switch in the header line of the
  model strip are gone (since 1.11).

Notes
  Built on Ubuntu 24.04 against glibc 2.39 (needs 2.38 or newer).
  Yamaha is a trademark of Yamaha Corporation; this is an independent
  circuit simulation, not affiliated with or endorsed by them.

NEW NAME (1.8)
  The plugin is now called Lametta B100-III (before: Yamaha B100-III). It is a
  rebuild of the Yamaha B100-112III / B100-115III bass amplifier after its service manual; Yamaha is a
  trademark of Yamaha Corporation, this is an independent simulation.
  No change in sound. File names and the plugin ID changed (Lametta_B100III.clap / .vst3,
  de.tonestack.lametta-b100iii): projects that used the old plugin do not find it any more;
  insert the new one and set the controls again. Remove the old files
  Yamaha_*.clap / Yamaha_*.vst3 by hand if you installed them yourself
  (the update script and the Mac installer do it).
