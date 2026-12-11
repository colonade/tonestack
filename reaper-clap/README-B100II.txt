Lametta B100-II Bass Amp - CLAP and VST3 plugin for REAPER and other hosts (Linux x86-64 and ARM64, Windows x86-64)
Version 1.29

Two formats, one engine
  Lametta_B100II.clap and Lametta_B100II.vst3 contain the same code and sound identical
  (checked sample by sample). Use whichever your DAW prefers; REAPER
  handles both. CLAP is the native format, the VST3 is built from it with
  clap-wrapper (free-audio, MIT) and the VST3 SDK 3.8 (Steinberg, MIT) and
  passes Steinberg's validator (47 of 47 tests). A project saved with one
  format does not load its settings into the other.
  Third-party licenses (MIT, public domain; Mac Audio Unit also Apache 2.0): THIRD-PARTY-LICENSES.txt.

Updating
  Close REAPER first. Copying a new .clap over the file a running REAPER has
  loaded makes REAPER crash (at once or a while later). scripts/update-
  tonestack.sh refuses to run while REAPER is open and never overwrites a
  plugin file in place.

Installation (CLAP)
  mkdir -p ~/.clap && cp Lametta_B100II.clap ~/.clap/
  In REAPER: Options > Preferences > Plug-ins > CLAP: add ~/.clap to the
  path if it is not there and press "Re-scan". The plugin then appears in
  the FX browser under CLAP as "Lametta B100-II Bass Amp".

Installation (VST3)
  mkdir -p ~/.vst3 && cp -r Lametta_B100II.vst3 ~/.vst3/
  (Lametta_B100II.vst3 is a folder - copy it as a whole.) REAPER searches ~/.vst3
  by default; otherwise add it under Options > Preferences > Plug-ins >
  VST, then "Re-scan". The plugin appears under VST3 as "Lametta B100-II Bass Amp".

What it is
  The same engine as the web simulator (https://tonestack.fluxstatus.de/
  lametta-b100ii/), translated to C++: the whole PA board of the B100-115II
  from the 1979 service manual - TR101 source follower input, tone controls
  (treble, middle, bass), TR102, volume, TR103/TR104, TR105 with the five
  gyrator EQ bands (60, 150, 320, 640, 1250 Hz) - as a linear network solved
  sample by sample. Optionally the MA board power amp with its clipping and
  a 15" speaker. Same results as the WebAssembly core of the web page
  (checked against it: identical, LOW jack within floating-point rounding).

Parameters
  Input jack (HIGH / LOW, LOW = -12 dB like the real jacks), Volume, Treble,
  Middle, Bass (0-10), EQ 60/150/320/640/1250 Hz (-5 ... +5, 0 = flat, about
  +10 / -9.5 dB at the ends), Pot taper (volume and tone pots, all A = log on
  the amp: log 15 % = original, log 10 %, linear), Power amp, Instrument
  level, Speaker, Output level.
  Defaults: HIGH, all controls 5, EQ flat, log 15 %, power amp off, speaker off.

User interface
  Photo of the front panel with turnable knobs: drag vertically (mouse wheel
  works too), double-click = centre. Click the HIGH or LOW jack to plug in
  there. Model strip below (settings that do not exist on the amp): toggle
  switches for POWER AMP and SPEAKER (lever up = on, click to flip, mouse
  wheel up/down), the
  power amp peak meter, INPUT (instrument level) and OUTPUT (level in dB).
  Text in the lower part is sized for the screen (12-14 pixels at the
  default width), independent of the photo resolution. Every change is sent to
  REAPER as a parameter (automatable); REAPER's own parameter view stays
  available via its UI button. The window can be resized.
  Needs libcairo2 and libX11 (present anyway with REAPER on Linux).

Power amp (MA board)
  Off (default): the output is the PA board output, linear, with the level
  relative to the input: all controls at 5 (log taper) give about -20 dB at
  1 kHz and -9 dB at 100 Hz, Volume 10 about -4 dB / +7 dB - use OUTPUT to
  make up. On: the whole amp with absolute levels. INPUT
  sets the peak voltage of your playing at the jack (see "Input level")
  (default 100 mV - a passive bass peaks around 100-300 mV, an active one
  up to 1 V). The chain is calibrated to the service manual (table 3: 0.775 mV
  at HIGH give 2.2 V at the speaker, 69 dB): TR101 x8.7, PA board, MA board
  x83 (1 + 820k/10k). The MA board clips at about +-42 V (100 W at 8 ohm clean
  = 40 V peak; soft knee from 38 V), then passes the 2200 uF output capacitor
  (9 Hz high-pass into 8 ohm). 48 V = 0 dBFS at the output, so a clean amp
  peaks at -1.2 dBFS; heavy clipping can go a little above 0 dBFS because the
  output capacitor tilts the clipped waveform - turn OUTPUT down then.
  The POWER AMP meter shows the peak the stage is asked for before clipping
  (0 dB = 42 V) and turns red when it clips.

Speaker
  The SPEAKER toggle (parameter "Speaker") adds a 15" bass speaker after the
  amp: Eminence Legend CB158, Thiele-Small data from the data sheet (Fs 34 Hz,
  Qts 0.34, Vas 336 l, Re 6.15 ohm, Le 0.33 mH), in a 78 l vented box tuned to
  50 Hz, the size of an Ampeg Portaflex cabinet and Eminence's own
  recommendation for this driver. Low end from the acoustic equivalent
  circuit (-3 dB at 61 Hz, +1.7 dB around 100 Hz); top end: voice-coil
  inductance (3 kHz) plus an estimated second-order roll-off at 4 kHz for cone
  break-up. No room, no microphone. Same model as in the Laney plugin.

Frequency response
  Below the model strip the plugin draws the small-signal frequency response
  of the current setting (blue), relative to 1 kHz, from the same network as
  the audio (complex nodal analysis, 20 Hz to 20 kHz), with input divider
  and speaker when selected. Dashed grey: the service-manual setting (volume,
  treble, middle, bass 10, EQ flat) with the same jack and speaker. E and B
  mark the low E (41 Hz) and low B (31 Hz) of a bass. The plot ends at the
  power amp input (MA board input network included); the power amp itself is
  flat above 20 Hz apart from its clipping.

Input level (INPUT, since 1.19)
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
  In this plugin INPUT only acts with the power amp on; with it off, the
  linear output stays relative to the track, as before.
  Projects saved with an earlier version keep the old meaning (INPUT = the
  voltage at 0 dBFS of the track) and sound as before; the line then reads
  "at 0 dBFS (old)", a click switches to the new behaviour (parameter
  "Input reference").

1.29
  No crash when a host passes an input port with no channels (a pathological case);
  sound unchanged.

1.28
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

1.27
  Parameter values that are not finite numbers (NaN, infinity), sent by a
  host or a script, are now ignored; before, they set the control to its
  maximum. Sound unchanged.

1.26
  Windows version (VST3 and CLAP with the same front panel, installer and
  ZIP). Project state and values typed into the host no longer depend on the
  number format of the system (decimal comma). Windows: the window follows a
  change of the display scaling while it is open, and the mouse wheel also
  works when Windows sends it to the focused window. Packages now include
  the GPL licence text (LICENSE.txt). Sound unchanged.

1.25
  The lettering "MODEL (not on the amp)" in the header line of the model
  strip is gone; the plugin version stays there. Sound unchanged.

1.24
  The value popup at the knobs is gone (it appeared while turning a knob
  or with the mouse over a control); with it the switch VALUE POPUP in the
  header line of the model strip. Sound unchanged.

1.23
  Fixed: a double-click on INPUT set 292 mV instead of the default
  100 mV (since 1.22). Sound unchanged.

1.22
  INPUT goes up to 5000 mV peak (was 1000 mV), for active instruments and
  for driving the first stage hot; the value is also shown in dBu (see the
  paragraph on INPUT). The knob covers the new range, so 100 mV now sits a bit
  further left. Saved projects keep their value, and the sound at the
  same INPUT value is unchanged (bit-identical). VST3 only: hosts store
  automation as a fraction of the parameter range, so INPUT automation
  recorded with an earlier version plays back at a different voltage;
  redraw it if you used it.

1.19
  - INPUT now means the peak voltage of your playing: the plugin remembers
    the highest input peak and scales to it (see "Input level"). Before, it
    was the voltage at 0 dBFS of the track, so a track peaking at -12 dBFS
    reached the amp with only a quarter of the set voltage. Old projects
    keep the old behaviour and sound bit-identical.

1.18
  - Rebuilt with the shared solver code of the SVT-CL 1.4 (matrix of the
    Newton step built per device block). Sound bit-identical to 1.17.

1.17
  - Rebuilt with the shared solver code of the other plugins (faster matrix
    products). This plugin does not use that solver: sound bit-identical
    to 1.16, CPU unchanged.
  - Fixed: after inserting or enabling the plugin on a record-armed track
    it stayed silent for live input (meters dead) until Play was pressed
    once. The idle mode after silence is now internal only; the plugin no
    longer asks the host to stop calling it.

1.16
  - POT TAPER toggle back in the model strip (removed in 1.11): taper of
    Volume, Treble, Middle and Bass (A25K / A1K): LOG 15 % (as on the amp,
    unchanged default), LOG 10 % or LINEAR. The parameter kept its number,
    old projects load unchanged. Same selector on the web page.

1.15
  - INPUT and OUTPUT drawn like in the Laney and the AmpFett: round knob
    with name and value below it.

1.14
  - Reset (VST3 hosts call it when processing stops) only marks a restart and
    no longer rebuilds the engines.
  - Removed without closing the window first: the window timer is now
    unregistered (Linux).
  - Mac (Audio Unit, VST3): the window draws the photo and printing once per
    size in screen pixels and keeps its text layouts; measured on an M1: 4 to
    6 ms per frame, 1 to 7 % of one core with the window open while playing
    (under Rosetta up to about 10 %). The window's class name is now unique
    per loaded file: before, the VST3 and the Audio Unit (or an old and a new
    copy) used the same name, and when a host loaded both, the window could
    run code from the other file and crash once that file was unloaded.

1.13
  - X11 error handling only during the plugin's own window calls. Before,
    each plugin hooked permanently into the process-wide X error handler
    chain; with several of our plugins loaded and one removed first, that
    chain could point into unloaded code. Tested: host window destroyed
    under an open plugin window, no crash, host handler restored afterwards.

1.12
  - Plugin window: much cheaper to draw. The photo used to be rescaled for
    every frame (about 30 times a second) and the window redrawn whenever a
    meter moved by a hair; with the window open that cost up to half a CPU
    core on the GUI thread, which the CPU figure in the model strip does not
    include (it measures only the audio processing). Now the photo is
    scaled once per window size, meters redraw only when a bar moves by a
    pixel, the CPU figure updates twice a second. Measured here: Laney window
    45 % -> 7 % of a core, Yamaha 18 % -> 1.4 %, AmpFett 22 % -> 2.8 %.

1.11
  - POT TAPER switch removed: volume, treble, middle and bass are always
    logarithmic as in the original (service manual: A25K, A1K; A =
    logarithmic, as the former default). The parameter stays hidden for old
    projects but has no effect.

1.10
  - Mono tracks: input and output can now be mono or stereo (1->1, 1->2,
    2->1, 2->2). Logic offers Audio Units on a mono track only with a mono
    input; with stereo only, the plugin most likely did not show up there.
    Sound unchanged (the engine works in mono anyway).

1.9
  - Switching the FX off and on again in REAPER: the circuit resumed from
    the state frozen when it was switched off, a short odd sound. Now it
    starts from rest with all controls in place (after start of processing
    or a pause of more than 0.2 s). Sound otherwise bit-identical to 1.8.

1.8 (code audit, schematic re-check)
  - EQ: the G50K pots have a grounded centre tap (schematic). With the knob
    at 0 the band is now switched off completely; boost/cut at the ends is
    +10 / -9.5 dB, exactly the Table 7 value of the service manual (before
    +11 to +12 dB).
  - Power amp (MA board) input: 10 kOhm and 3300 pF to ground, 1 uF to the
    gate of TR301. The 3300 pF roll off the treble (-3.3 dB at 10 kHz), which
    is exactly what the factory curve Fig. 1 shows: the model now matches
    Fig. 1 within 0.6 dB from 40 Hz to 19 kHz (before: 3.3 dB off at 10 kHz).
  - MA board gain from the schematic: 1.8 MOhm feedback against
    100 kOhm || (10 kOhm + 1 uF), 199x (46 dB) above 16 Hz. The chain is still
    calibrated to Table 3 (0.775 mV at HIGH -> 2.2 V at the speaker).
  - Without the power amp the output is about 7 dB quieter than in 1.7 (the
    MA input network now loads the PA board as in the real amp); turn up
    Output level if needed.
  - Instrument level glides over 20 ms (no click when changing it with the
    power amp on); output level glides too.
  - Plot grid lines and redraw fixed; no memory leak when closing the window.

1.7
  The plugin now also exists for macOS (Audio Unit for Logic and VST3,
  Apple Silicon and Intel, from macOS 11) with the same front panel. Linux:
  internal restructuring only, sound and panel identical to 1.6.

1.6
  The plugin version is shown in the plugin window (model strip, "PLUGIN
  VERSION 1.6"), so you can check in REAPER which build is loaded.
  Pot values checked once more against the schematic and the parts list of
  the service manual (PA board): Volume A25K, Treble A25K, Bass A25K (wired
  as variable resistor), Middle A1K (variable resistor), equalizer 5 x G50K
  with center click. All values and connections match the model; POT TAPER
  applies to volume, treble, middle and bass (the A pots). The service
  manual does not define the "G" curve of the equalizer pots; they are
  modelled linear (the end positions +-10 dB do not depend on it).
  Sound unchanged (bit-identical to 1.5).

1.5
  Tested like the web simulators (latency, CPU load, every parameter,
  clicks when switching). Latency 0 samples, CPU about 3 % of one core.
  Fixed: switching POWER AMP and SPEAKER produced a click (the power amp
  path and the speaker filter were switched hard and reset). Both are now
  cross-faded over 20 ms and the speaker filter keeps running; the jump at
  the switch went from 21x and 99x the steepest slope of the music to 1.5x
  and 1.1x. Sound otherwise unchanged; CLAP and VST3 bit-identical.

1.4 (crash fixes - please update)
  An X11 error on the plugin's own window (drawing into or destroying a
  window the host had already removed, e.g. when closing the editor) went
  to Xlib's default handler, which ends the whole process (REAPER). The
  plugin now ignores X errors on its own display connection, notices when
  the host destroys its window, and serialises all editor calls (with
  VST3 the wrapper may call the timer from a helper thread). INPUT and
  OUTPUT knobs can be turned again (1.3 missed them when hit-testing).
1.3
  Model strip with toggle switches (power amp, speaker, three-position pot
  taper); all text below the photo enlarged and sized in screen pixels
  (before: about 7 pixels at the default width). Audio unchanged.
1.2
  VST3 version (same engine, sound bit-identical to the CLAP). Knob drags
  in the plugin window are now sent to the host as gestures (begin, values,
  end), so REAPER records them as automation in touch/latch mode and a VST3
  host learns about them at all. Audio unchanged.
1.1 (code review)
  Non-finite input samples are treated as silence and a diverged circuit
  state restarts the filter instead of outputting NaN; denormals are
  flushed; state is saved with full precision; with a mono input the second
  engine is no longer kept running. Audio bit-identical to 1.0.

Polarity and latency
  The output has the same polarity as the input (the PA board itself
  inverts; the engine undoes that). No latency.

Idle
  After 0.5 s of silence at the input with the output decayed, the plugin
  tells REAPER it may stop calling it (CLAP "sleep") and outputs silence
  itself; the CPU line then shows "idle (silent input)".

VALUE POPUP (removed in 1.24)
  The value popup at the knobs and its switch in the header line of the
  model strip are gone (since 1.24).

Notes
  True stereo: left and right are processed by two independent engines. A
  mono input is sent to both channels.
  Built on Ubuntu 24.04 against glibc 2.39 (needs 2.38 or newer).

NEW NAME (1.21)
  The plugin is now called Lametta B100-II (before: Yamaha B100-II). It is a
  rebuild of the Yamaha B100-115II bass combo after its service manual; Yamaha is a
  trademark of Yamaha Corporation, this is an independent simulation.
  No change in sound. File names and the plugin ID changed (Lametta_B100II.clap / .vst3,
  de.tonestack.lametta-b100ii): projects that used the old plugin do not find it any more;
  insert the new one and set the controls again. Remove the old files
  Yamaha_*.clap / Yamaha_*.vst3 by hand if you installed them yourself
  (the update script and the Mac installer do it).
