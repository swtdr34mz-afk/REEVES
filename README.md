# REEVES

A 16-voice (or 8-voice) bi-timbral polysynth in the manner of the Sequential **Prophet Rev2**, as a **VST3** for
Windows and the Mac, an **AU** for the Mac, a **standalone app** and a plugin for **Akai MPC** hardware. By
**swtdr34mz**. Its sound is its own: the Rev2's DCO shapes (with SHAPE MOD), a Curtis-style low-pass and the Rev2's
digital envelopes, built on the band-limited oscillators of [PROPHET 67](https://github.com/swtdr34mz-afk/PROPHET-67-VST).

Unofficial: not made, endorsed or supported by Sequential.

## Download

[Actions](https://github.com/swtdr34mz-afk/REEVES/actions) → the newest green run → **Artifacts** at the bottom:
`REEVES-Windows`, `REEVES-macOS` or `REEVES-MPC` (a GitHub sign-in is needed for artifacts).

## Rev2-Sounds laden (kurz auf Deutsch)

Auf das Display klicken → ganz unten **Import Rev2 SysEx file (.syx)...** → die `.syx`-Datei wählen. Alle Programme
darin landen unter **YOUR PROGRAMS**, in einem eigenen Untermenü mit dem Namen der Datei (je 128 pro Untermenü).
Gespeichert werden sie in `Dokumente/REEVES/Programs/<Dateiname>/`. Zum Entfernen den Ordner löschen.

## Installieren (kurz auf Deutsch)

**Windows (Cubase):**
1. Zip entpacken.
2. Den Ordner `REEVES.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren.
3. Cubase starten (oder *Studio → VST-PlugIn-Manager → Aktualisieren*). REEVES steht unter den Instrumenten,
   Hersteller swtdr34mz.
4. `REEVES.exe` ist die Standalone-App. Audio- und MIDI-Gerät stellt man unter *Options* ein.

Windows SmartScreen kann beim ersten Start der App warnen (sie ist nicht signiert): *Weitere Informationen →
Trotzdem ausführen*.

**Mac (Ableton, Logic, ...):** Am besten die `.tar.gz` nehmen (Doppelklick entpackt sie; bei der `.zip` haben manche
Macs die Signatur der Plugins verloren). `REEVES.vst3` nach `~/Library/Audio/Plug-Ins/VST3/`, `REEVES.component`
nach `~/Library/Audio/Plug-Ins/Components/`. Dann einmal im Terminal:
```
xattr -cr ~/Library/Audio/Plug-Ins/VST3/REEVES.vst3 ~/Library/Audio/Plug-Ins/Components/REEVES.component
```
Die Plugins laufen auf Apple Silicon und Intel-Macs (eine Datei für beide).

**MPC:** siehe [mpc/plugin/README.md](mpc/plugin/README.md).

**Linux (Bitwig, Reaper, Ardour, ...):** Die `.tar.gz` entpacken. `REEVES.vst3` nach `~/.vst3/` kopieren, `REEVES.lv2` nach `~/.lv2/`. Die App `REEVES` startet auch ohne DAW. 64 Bit, gebaut auf Ubuntu 22.04.

## What it has

- **8 or 16 voices** (VOICES on the panel: the Rev2's two models), shared by the two layers: SINGLE gives all to A,
  **STACK A+B** and **SPLIT A|B** half to each (the split point in MISC PARAMS).
- Per voice: **two oscillators** (sawtooth, saw+tri, triangle, pulse; SHAPE MOD on each), a **sub octave**, noise,
  hard **SYNC**, **OSC SLOP**, glide (four modes, a rate per oscillator), a **Curtis-style low-pass** (4-pole,
  self-oscillating, or 2-pole) with **AUDIO MOD**, three **DADSR** envelopes (the auxiliary one with REPEAT),
  **four LFOs** (KEY SYNC, CLK SYNC).
- **Modulation**: eight slots of 22 sources and 53 destinations (the Rev2's lists), plus the mod wheel, pressure,
  breath, velocity and foot routes (MISC PARAMS).
- Per layer: an **EFFECT** (Delay Mono, DDL Stereo, BBD Delay, Chorus, Phaser High / Low / Mst, Flanger 1 / 2,
  Reverb, Ring Mod, Distortion, HP Filter), a clock, an **ARP** (up, down, up+down, random, assign; range,
  repeats, relatch), the **poly sequencer** (64 steps of up to six notes, recorded from the keys with rests and
  ties) and the **gated sequencer** (four tracks of 16 steps, each its own length, SLEW).
- **UNISON** of 1 to 16 voices with DETUNE and KEY MODE, and CHORD memory.
- **LOW SPLIT** (on the panel in place of the sequencer): below POINT the left hand plays SPLIT octaves lower (-1 to -3);
  LOW HOLD keeps the left hand's notes until a new one is played there. It works on the MIDI notes, so both layers,
  the arp and Split A|B all follow it.
- **HOST SYNC**: the clocks, synced LFOs and delays follow the DAW's tempo and position.
- 32 factory programs; WRITE keeps your own (Documents/REEVES/Programs).
- **Rev2 SysEx import**: click the display, *Import Rev2 SysEx file (.syx)...*: every program in a Prophet Rev2
  program dump (your own Rev2's, or a bank you own) becomes one of your programs, both layers, A/B mode, split point
  and sequences included, in a folder named after the file (a menu of its own under YOUR PROGRAMS). REEVES itself
  ships none of these sounds.
- **QUALITY** (GLOBAL page): HIGH runs the oscillators and filters at 4x the sample rate, ECO at 2x (less CPU).

## The panel

The panel is the Rev2 desktop module's (no keys: play it from a MIDI keyboard or the DAW). As on the Rev2: the display shows what was touched last. **MISC PARAMS**, the modulation's **SOURCE** /
**DESTINATION**, the ARP's **MODE**, the sequencer's **MODE** / **DESTINATION** / **RECORD** and **Global** open
their pages; **PARAMETER** picks a line, **VALUE** sets it. With the mouse: the wheel over the display is VALUE, a click
on it picks from a list (or a program), the gated sequencer's steps are drawn with the mouse. **SELECT** in
MODULATION picks the slot, the LFO buttons 1-4 the LFO the knobs show. **Edit Layer B** shows layer B.

The factory programs' sequences still play inside the engine, but the VST's panel has no sequencer controls.

**LIGHT and GRAPHICS** (in the top strip): LIGHT opens the lamp - five scenes (STUDIO, DAYLIGHT, EVENING, STAGE, NIGHT), drag the lamp over the small panel (double-click: the scene's own place), WARM / COOL and SOFT / HARD. GRAPHICS HQ lit renders every knob and button its own and finest; off, lighter for slower computers. Both are remembered for every instance.

**Section zoom:** click a section's name (OSCILLATORS or LOW-PASS FILTER) and that section fills the window, sharp and fully playable. The X, ESC, a click beside it or on its name again brings the whole panel back.

## Hardware link (your real Rev2)

**HW LINK** (under the name) connects REEVES to a Prophet Rev2 over its own MIDI ports (a VST3 host passes no SysEx
to a plugin, so REEVES opens them itself; on Windows a port can be used by one program at a time). **GET** the sound
being played, a program, a bank or all of them: each lands in a library (*Documents/REEVES/Hardware Library*, one
.syx per sound, exactly as the Rev2 sent it). **LOAD** a sound into REEVES, **PLAY** it on the Rev2, **WRITE** it into
one of its programs. **FOLLOW**: turn a knob in REEVES and the Rev2's turns with it (NRPN, both layers). On the Rev2:
GLOBAL > *MIDI Param Receive* NRPN (or All), *MIDI SysEx* on. The Rev2's description (`swtd-hw/synths/`) is shared
with the browser librarian [0MN1](https://swtdr34mz-afk.github.io/0MN1/).

## Phone remote

**PHONE** (under MISC PARAMS, beside UNISON and HOLD): switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets layer A's filter, both envelopes and character (shape mods, sub, noise, slop, FX mix, spread, volume), ARP / SEQ / UNISON, detune, glide, HOLD, PANIC and the programs (< >).
Nothing to install; *New link* makes old codes stop working. Windows may ask once about network access: allow it for
private networks.
**EDIT** on the phone makes it your own page: hide controls, add any other control of the plugin, move and rename them, pick knob / fader / list and make your own tabs (saved on this computer; **DEFAULT** brings the original back).

## Building

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
JUCE 8 comes from GitHub. The engine's tests: `cmake -S tests -B build-tests && cmake --build build-tests && build-tests/engine_tests`.

## Licence

MPL-2.0 (LICENSE). Fonts: Fira Sans and Anonymous Pro, SIL Open Font License (fonts/).

- **Tooltips:** hold the mouse over a control: its name and one line on what it does. The **?** opens the manual and switches the tooltips off and on (for all swtdr34mz plugins).
