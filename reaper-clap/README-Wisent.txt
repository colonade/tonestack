Wisent Echoreck (after Binson Echorec PE 603 T) - CLAP and VST3 plugin for REAPER and other hosts (Linux x86-64 and ARM64, Windows x86-64)
Version 1.10

New in 1.10: corrections after a second independent review (twelve
separate checks of the circuit, the drum, the plugin and the page). The
sound changes:
- The whole unit (not only the record side) now runs at twice the rate up to
  48 kHz; the half-band filters sit only at the input and output. Until 1.9
  the playback side ran at the plain rate: the head resonance moved into the
  audible range, so at 44.1/48 kHz with a fast drum (VARISPEED 1.7x and up)
  the loop whistled at about 16 kHz even with LENGTH OF SWELL at 0. Treble
  and the timing of the loop are now the same at 44.1, 48 and 96 kHz.
- Heads after the data sheet of the Binson heads (B2/Export): playback head
  0.9 H with a loss resistor (resonance about 10.6 kHz, at most 3.5 dB lift),
  record head 0.3 H (until 1.9: 0.1 H, assumed). Spacing loss 33 um
  (matched: the echo up to 8 kHz sounds as in 1.9), input capacitance of
  V5B at the end of the feedback path.
- Feedback trimmer TF set so one feedback head runs away from LENGTH OF
  SWELL about 8 (manual: "8 or 9"; until 1.9: 8.9). The playback heads sit
  a few hundredths of a millimetre off the exact spacing (assumed): with
  exact spacing several feedback heads together hardly ever ran away; now
  they do, a little earlier than one head alone.
- The drum keeps track of where each spot of the wire is: a head reads the
  spot at its distance. Changing the speed now sounds like on the unit
  (pitch = speed now against speed at recording); until 1.9 a fast
  VARISPEED sweep read up to 55 times too fast and ran backwards when
  slowing down. Drum 443.8 mm/s and heads 33.02 mm apart (71 rpm as
  measured, 0.845 s per turn; echo times unchanged). Wow (0.05 %) is a speed
  variation now, like WOBBLE. The playback filter is longer at slow speed
  (no more bass loss at 0.25x).
- The calibration no longer depends on the settings at the moment the
  plugin is set up (up to 1.4 dB difference before). The dry signal is fed
  with the source resistance of the TD tap (the echo was 0.3 dB too quiet).
  Record side computed with a ten times tighter tolerance (less residue on
  quiet signals).
- WOBBLE, LEVEL and OUTPUT glide instead of jumping (clicks); WOBBLE now
  also applies after the host reactivates the plugin. Knobs glide at the
  same speed for every buffer size, parameter changes take effect at their
  time in the block, and turning a knob no longer allocates memory in the
  audio thread.
- A single NaN or infinite input sample no longer silences the plugin until
  the next activation; reset/start returns the whole unit to rest (until 1.9
  only the drum was cleared, old echoes came back).
- Reported tail: tied to at least one feedback head, at least five passes of
  the latest head, threshold for the number of pressed feedback heads.
  Latency changes are reported to the host. Stepped parameters at 0.5 now act
  as shown; typed values are case-insensitive and clamped ("2 V" = 2000 mV);
  broken project states are rejected; projects from 1.0 load with DRY 6.7
  as then. The magic eye follows the voltage at R1/TM like the EM84 in the
  schematic (47 ms attack). HEAD knobs snap to the original positions.

New in 1.9: Values typed into the host in its units are read back correctly
(the note on derived values in the parameter text, dBu, Hz, decay at other
frequencies, belonged to the common text of all plugins; the Wisent has no
such derived values). After loading a project the
plugin tells the host that its values changed (CLAP: params rescan; VST3:
kParamValuesChanged); an empty state is rejected. Linux: built hardened
(BIND_NOW, RELRO, _FORTIFY_SOURCE, stack protector) and stripped; the CLAP
file exports only clap_entry (until now also about 900 symbols of its
built-in libstdc++); the VST3 bundle carries
Contents/Resources/moduleinfo.json; also for Linux ARM64 (Debian package and
archive). Checked with Steinberg's VST3 validator, pluginval and
clap-validator. Sound unchanged.

New in 1.8: corrections after an independent review. The trimmer TD (DRY)
now gives the plan ratio 0.04 V / 0.06 V under its load (330 k + 47 k):
default 8.7 instead of 6.7, so the echo sits 4 dB lower against the dry
signal than before. Projects saved with DRY 6.7 keep that setting and play
4 dB quieter with the same balance; set DRY to 8.7 for the plan setting.
The coupling capacitor before the grid of V3A (drawn in the factory wiring
diagram) is now in the circuit (10 nF, value from the PE 603 TU drawing).

New in 1.7: Windows version (VST3 and CLAP with the same front panel,
installer and ZIP). Project state and values typed into the host no longer
depend on the number format of the system (decimal comma). Windows: the window
follows a change of the display scaling while it is open, and the mouse wheel
also works when Windows sends it to the focused window. Packages now include
the GPL licence text (LICENSE.txt). Sound unchanged.

New in 1.6: the tooltips of LEVEL, WOBBLE and OUTPUT no longer end in
"(model)". Sound unchanged.

New in 1.5: the switch LINK (model) next to the HEAD knobs locks the four
heads together: turning one HEAD knob moves all four in proportion, so the
rhythm stays (for example 1 : 2 : 3 : 4) until a head reaches 20 or 770 ms.
Off by default; projects saved with earlier versions load with LINK off.
The lettering "MODEL (not on the unit)" above the model controls is gone.
Sound unchanged.

New in 1.4: HEAD 1 to HEAD 4 (model): each playback head can be moved along
the drum, 20 to 770 ms at 50 Hz (original 74 / 149 / 223 / 298 ms); beyond
770 ms with VARISPEED (0.75x: up to 1027 ms). WOBBLE now also makes the
drum wow (up to +/-1 % speed once per turn), so the pitch of the echoes
wavers. Projects saved with earlier versions load with the original head
positions; with the original positions and WOBBLE 0 the sound is
unchanged (bit for bit).

New in 1.3: the value popup at the knobs is gone (it appeared while turning
a knob or with the mouse over a control); with it the switch VALUE POPUP in
the header line of the model strip. Sound unchanged.

New in 1.2: WOBBLE (a worn drum whose disc does not run true) as a model
control. Default 0 = as in 1.1 (bit for bit); projects saved with 1.0 or
1.1 load unchanged.

New in 1.1: DRY (the trimmer TD, dry level) and VARISPEED (drum speed
0.25x to 2x, a later modification) as model controls; VOLUME default 10;
trimmer TSW fully open (SWELL louder); V3A as a real tube (limits the echo
when the loop runs away). Projects saved with 1.0 load unchanged (the new
controls take their defaults).

Two formats, one engine
  Wisent_Echoreck.clap and Wisent_Echoreck.vst3 contain the same code and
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
  mkdir -p ~/.clap && cp Wisent_Echoreck.clap ~/.clap/
  In REAPER: Options > Preferences > Plug-ins > CLAP: add ~/.clap to the
  path if it is not there and press "Re-scan". The plugin then appears in
  the FX browser under CLAP as "Wisent Echoreck (after Binson Echorec PE
  603 T)".

Installation (VST3)
  mkdir -p ~/.vst3 && cp -r Wisent_Echoreck.vst3 ~/.vst3/
  (Wisent_Echoreck.vst3 is a folder - copy it as a whole.) Then "Re-scan".

What it is
  A tube echo with a magnetic drum, modelled after the schematic of the
  Binson Echorec PE 603 T (a redrawing of the factory schematic). The
  signal is written onto steel wire on a rotating drum; four playback heads
  33 mm apart read it 74, 149, 223 and 298 ms later (50 Hz mains), a
  permanent magnet erases before the next turn. "Binson" and "Echorec" are
  trademarks of their owners; this plugin is independent and no
  measurement of a unit.
    Tubes      input stage V4A, mixer V5A/V5B (ECC83) and record amplifier
               V6A (ECC82) as a time-domain circuit with the part values of
               the schematic (the whole unit at twice the sample rate up to
               48 kHz).
    Drum       record current with bias as a 12 kHz low-pass and a soft
               saturation of the wire (assumed: about 8 dB above the input
               level in the schematic, 9.5 dB above 1 V at the anode of
               V6A); playback as the derivative with spacing loss (33 um
               effective, matched) and gap loss (5 um); erase residue
               -50 dB, wire noise, wow +/-0.05 % per turn (the figure of a
               turntable, assumed). Speed 443.8 mm/s at 50 Hz (71 rpm),
               532.6 mm/s at 60 Hz; drum data measured on a T7E (Effectrode),
               not on a PE 603 T. Heads 2 to 4 sit +0.10 / -0.05 / +0.07 mm
               off the exact spacing (assumed).
    Heads      playback 0.9 H, 650 Ohm with a 68 k loss resistor (assumed),
               record 0.3 H, 450 Ohm (data sheet of the B2/Export heads;
               not proven for the PE 603 T).
    Playback   one ECC83 stage per head, switch matrix, passive tone control,
               VOLUME and the cathode follower V4B (linearized at their
               operating points: 50 mV rms at the plan level, up to 0.5 V
               when the loop runs away); V3A as a tube (cathode 1.40 V as in
               the schematic), it limits only when the loop runs away with a
               fast drum. V6B is not part of the model (no task in the
               signal path).
    Matrix     the schematic shows the contacts without rest position. The
               model reads it as: lower row = heads to the output, upper
               row = heads into the feedback; ECHO without feedback, REPEAT
               with, SWELL = all four heads to the output (trimmer TSW fully
               open assumed: each head still about 4 dB quieter) plus
               feedback. Through the swell bus, switched-off heads leak in at
               about -36 dB against the echo; in ECHO an upper button still
               couples its head to the output at about -20 dB.

Controls
  On the unit:
  INPUT          record level (log taper). The magic eye shows the record
                 current against the saturation of the wire: when the two
                 bands meet, the wire saturates. Default 2.5.
  LENGTH OF SWELL  feedback. With one feedback head the loop starts to
                 oscillate at about 8.0 (50 Hz) or 7.1 (60 Hz: less
                 spacing loss); with VARISPEED at 2x already at about 1.9,
                 below about 0.55x not at all. Several feedback heads run
                 away earlier (at 50 Hz two heads from 6.8 to 7.4 depending
                 on the pair, all four from 6.8). These figures hold for
                 WOBBLE 0 at 44.1 kHz and up. At normal speed a runaway loop
                 settles at about -18 dBFS peak (the wire saturates); with a
                 fast drum it is loud: at 60 Hz and 2x about +1 dBFS peak,
                 with BASS and TREBLE at 10 about +9 dBFS. It never goes
                 fully to zero (47 k below the pot): in REPEAT there is
                 always a second repeat at about -14 dB.
  VOLUME         echo level (log taper). Default 10. INPUT only feeds the
                 drum: with INPUT set so the eye just closes, the echo at
                 VOLUME 10 is about (-15 dB minus the input peak in dBFS)
                 against the dry signal; use DRY to take the dry back.
  BASS, TREBLE   passive tone control of the echo; clockwise = more. The
                 middle position is not flat.
  ECHO / REPEAT / SWELL, head buttons: see "Matrix" above.
  Additions:
  LEVEL          the voltage at the input for 0 dBFS (20 mV to 2 V peak,
                 default 200 mV, about a guitar).
  OUTPUT         -24 to +24 dB. The output is calibrated so the dry signal
                 keeps its level at 1 kHz.
  MAINS 50/60 Hz drum speed (the motor follows the mains); the change
                 glides in about 0.4 s. 60 Hz means a 50 Hz unit on 60 Hz
                 mains (factory units for the US had another motor shaft).
  DRY            the trimmer TD inside the unit (dry level), 0 to 10, plan
                 setting 8.7; 0 = echo only. The output is calibrated at 8.7.
  VARISPEED      drum speed 0.25x to 2x (log taper, default 1x). The
                 PE 603 T has a fixed-speed motor; variable speed was a later
                 modification with a new motor. Spacing loss and record
                 losses follow the wavelength: slower is duller and stops
                 self-oscillating, faster is brighter and runs away earlier.
                 Head 4 from 1.19 s (0.25x) to 149 ms (2x) at 50 Hz.
  WOBBLE         0 to 10, default 0. A worn drum: the disc does not run
                 true, and the spacing between wire and heads grows once
                 per turn by up to 30 um (WOBBLE 10) and goes back again
                 (sinusoidal). The disc is rigid, so every spot of the wire
                 keeps its spacing: it is recorded with it and read with
                 it, by each head at its own time. Spacing loss after
                 Wallace, assumed for recording as well as playback; at
                 50 Hz and WOBBLE 10 the worst spot loses 7.4 dB at 1 kHz
                 and 22 dB at 3 kHz, the bass hardly anything. You hear a
                 slow rise and fall of level and treble of the echoes in
                 time with the drum (0.845 s at 50 Hz); every echo and every
                 repeat meets another spot. The speed does not change. The
                 frequency response and echo pattern in the page show the
                 true-running drum. Up to about 7 % of a core more CPU at
                 WOBBLE 10.
                 From 1.4 the drum also wows (worn bearing): the speed
                 varies once per turn by up to +/-1 % (WOBBLE 10). An echo
                 hears the speed at playback against the speed at
                 recording, so its pitch wavers more the farther the head:
                 at 50 Hz and WOBBLE 10 about +/-0.6 % via head 1,
                 +/-1.1 % via head 2, +/-1.9 % via head 4. From 1.10 WOBBLE
                 glides (about 0.1 s) instead of jumping.
  HEAD 1 to 4    (from 1.4, model) position of each playback head along the
                 drum, set as the delay at 50 Hz and 1x speed, 20 to 770 ms
                 (original 74.4 / 148.8 / 223.2 / 297.6 ms, 33 mm apart).
                 All heads and the erase magnet have to fit on the 375 mm
                 circumference (one turn takes 0.845 s at 50 Hz), so 770 ms
                 is the limit at normal speed; with VARISPEED 0.75x a head
                 at 770 ms comes after 1027 ms (a little duller). Turning a
                 knob slides the head there in about 0.15 s, the pitch
                 glides like on a tape echo. Double-click = original; from
                 1.10 the knobs snap to the original positions.
                 Heads may pass each other.
  LINK           (from 1.5, model) on: turning one HEAD knob turns all four
                 in proportion (each head keeps its ratio to the others);
                 the movement stops when a head reaches 20 or 770 ms. A
                 double-click on a HEAD knob then sets all four to the
                 original. Off: each knob moves its own head only.

Measured (engine/tests/wisenttest.cpp)
  Operating points against the schematic: V4A 68 V (80), mixer 113 V
  (130), V6A 130.5 V (130). Echo times 74.4 / 149.0 / 223.1 / 297.8 ms plus
  latency (60 Hz: 62.0 / 124.2 / 185.9 / 248.1 ms). Feedback with one head,
  second against first repeat: -14 dB at LENGTH OF SWELL 0, -3 dB at 5,
  0 dB at 8. Small-signal echo pattern against the time domain within
  0.15 dB. Dry and echo at 1 / 10 / 15 kHz equal at 44.1, 48 and 96 kHz
  within 0.2 dB; VARISPEED 2 with LENGTH OF SWELL 0 decays at every rate.
  Loop threshold from the small-signal loop checked in the time domain
  (decays 0.03 below, grows 0.03 above). Heads moved to 50 / 400 / 600 /
  770 ms: echoes as set; VARISPEED sweep 0.25x to 2x: read rate equals
  speed now against speed at recording within 0.1 %. WOBBLE 10: pitch of
  the echo via head 2 +/-1.11 % (expected +/-1.10 %). NaN, infinite and huge
  input samples: output stays finite. Knob and button changes: no memory
  allocation. All checks also at 22.05 to 192 kHz.

Mono, latency, CPU
  Mono in (a stereo input is averaged: a signal on one channel only meets
  the drum 6 dB lower), mono out on both channels. Like the unit, the plugin
  inverts the dry signal (one inverting stage, then the cathode follower):
  in parallel with the original track, flip the polarity of one of them.
  Latency 3 samples up to 48 kHz, 0 at 88.2/96 kHz; from 176.4 kHz the
  whole unit runs at half the rate (latency 8 samples), from 352.8 kHz at a
  quarter (22). The plugin reports its tail (ECHO: up to the latest head;
  with feedback at least five passes of the latest feedback head, longer
  near the threshold; endless while the loop oscillates). CPU at 48 kHz
  about 35 to 40 % of one core, up to about 50 % while the loop runs away
  with a fast drum (measured on a slow shared machine; until 1.9 about 27 %:
  the playback side now runs at twice the rate and the record side with a
  tighter tolerance). When the input is silent and the echoes have died
  away, the plugin sleeps.

Interface
  The front panel is an own drawing (no photo, no logo): magic eye, INPUT,
  LENGTH OF SWELL, VOLUME, BASS, TREBLE, ECHO/REPEAT/SWELL, the head
  buttons (upper row feedback, lower row playback, with the delay of each
  head), and the model controls HEAD 1 to HEAD 4 (from 1.4) with the switch
  LINK (from 1.5), DRY, VARISPEED, WOBBLE, LEVEL, OUTPUT and the mains
  switch. Below it: mode, active heads with the delay of each head at the
  current speed, record level and drum speed.
  Drag a knob up/down, mouse wheel for fine steps, double-click = default.
  Click a button to press or release it.
