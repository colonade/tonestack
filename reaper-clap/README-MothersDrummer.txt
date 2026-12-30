Mothers Drummer (analog percussion synthesizer model) - CLAP and VST3 plugin for REAPER and other hosts (Linux x86-64 and ARM64, Windows x86-64)
Version 1.0

Two formats, one engine
  Mothers_Drummer.clap and Mothers_Drummer.vst3 contain the same code and
  sound identical. Use whichever your DAW prefers. CLAP is the native format,
  the VST3 is built from it with clap-wrapper (free-audio, MIT) and the VST3
  SDK 3.8 (Steinberg, MIT). A project saved with one format does not load its
  settings into the other.
  Third-party licenses: THIRD-PARTY-LICENSES.txt.

Updating
  Close REAPER first. Copying a new .clap over the file a running REAPER has
  loaded makes REAPER crash (at once or a while later). scripts/update-
  tonestack.sh refuses to run while REAPER is open and never overwrites a
  plugin file in place.

Installation (CLAP)
  mkdir -p ~/.clap && cp Mothers_Drummer.clap ~/.clap/
  In REAPER: Options > Preferences > Plug-ins > CLAP: add ~/.clap to the
  path if it is not there and press "Re-scan". The plugin then appears in
  the FX browser under CLAP as "Mothers Drummer (analog percussion
  synthesizer model)".

Installation (VST3)
  mkdir -p ~/.vst3 && cp -r Mothers_Drummer.vst3 ~/.vst3/
  (Mothers_Drummer.vst3 is a folder - copy it as a whole.) Then "Re-scan".

What it is
  A semi-modular analog percussion synthesizer modelled on the Moog DFAM
  ("Drummer From Another Mother", 2018): two VCOs (triangle / square) with
  hard sync and linear FM, white noise, a three-channel mixer, a 4-pole
  ladder filter (low-pass / high-pass), a VCA, three decay envelopes (pitch,
  filter, level) and an 8-step sequencer with one PITCH and one VELOCITY
  knob per step. VELOCITY sets the height of all three envelopes, so it
  changes pitch sweep and filter opening as well as loudness. The patchbay
  has 15 inputs and 9 outputs.
  Not affiliated with Moog Music; "Moog" and "DFAM" are trademarks of their
  owner and are named only to say what the model follows.

How close it is
  No schematic of the original is available. Signal flow, control ranges
  and jack levels follow the user's manual. Everything that shapes the tone
  is an estimate until it is measured on a real unit: oscillator frequency
  at knob centre, decay times of the pitch and level envelopes, envelope
  curve, depth of the envelopes and of the FM, saturation, resonance, and
  the whole high-pass mode (a placeholder built from the low-pass taps).
  The manual does not say what ADVANCE, TRIGGER and ADV/CLOCK do while the
  sequencer runs; that behaviour is assumed.

How to use it
  The plugin is an instrument and makes its own sound: put it on a track
  and click RUN / STOP. No MIDI notes are needed; if you send notes, every
  note-on fires the current step like the TRIGGER button (pitch and
  velocity of the note are not used - the step's knobs decide). TRIGGER fires the current step, ADVANCE moves
  to the next step without firing it. As on the original there is no reset:
  after a stop the sequence continues where it stopped.
  CLOCK (bottom right): "internal" uses the TEMPO knob (0.7 ... 700 steps
  per second); "host 1/16" follows the host tempo while the host plays, and
  the step follows the song position (eight sixteenths are one round).
  Patchbay: drag from an output jack to an input jack (or the other way
  round); click a patched input to pull the cable. One cable per input.
  EXT AUDIO: the box bottom right switches the NOISE / EXT mixer channel
  between the internal noise and the plugin's audio input.

Additions to the original
  Run / stop as a parameter, the host clock, notes as triggers, EXT AUDIO
  from the audio input (Linux and Windows; on the Mac the instrument has no
  audio input), OUTPUT and QUALITY. The default is the internal clock as on the original.

Parameters
  58: all knobs 0 ... 10 like the pots (the bipolar ones -5 ... +5), Pitch
  1-8 in volts (-5 ... +5, 1 V per octave), Velocity 1-8 in volts (0 ... 5),
  the switches, one source per patchbay input, Clock, Output level
  (-24 ... +24 dB), Quality (2x / 4x oversampling).

User interface
  Own panel design, drawn (no photo, no logo, not a copy of the original
  panel, jack order of its own). Knobs: drag vertically, mouse wheel
  (PITCH: one semitone), double-click = default. The line below the panel
  shows the value and meaning of the control under the mouse. Window
  resizable. Needs libcairo2 and libX11.

Latency and CPU
  12 samples (oversampling filter), at all settings. About 4 % of one core
  at 48 kHz (2x), about 7 % at 4x. Output is mono on both channels.

Changes
  1.0  First version.

Source and license
  https://github.com/colonade/tonestack - GPL-3.0, see LICENSE.txt.
