# REEVES – changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 3.2
- MPE: the slide (CC 74) no longer shuts the filter on controllers that start it at 0 (like the Osmose). New MPE SLIDE menu: UP ONLY (new default), AROUND KNOB (the old way, kept by older projects) or OFF, plus its depth. <!-- no-announce -->

## 3.1
- Turning a knob or automating it is smooth now: levels, effects and modulation amounts no longer move in small steps <!-- no-announce -->

## 3.0
- Windows: dragging the window's corner is smooth again. One picture is stretched, and drawn sharp the moment you stop. <!-- no-announce -->

## 2.9
- The BBD echoes stay as loud in mono as in stereo: left and right now come at the same time, the width cancels out in mono. <!-- no-announce -->

## 2.8
- Windows: less CPU load while knobs move or are automated with the window open <!-- no-announce -->
- Resizing the window is smoother: the panel is stretched while you drag and drawn sharp once it stands still <!-- no-announce -->

## 2.7
- Sound: the filter, the oscillators and the filter envelope measured again on a real Rev2 and brought closer to it. (Huge thanks to Dafonk, who did the recordings and the measuring!)
- CUTOFF now moves a semitone a step, RESONANCE sings from about three quarters up, KEY AMOUNT tracks from the lowest note
- SHAPE MOD is an even sweep over the whole knob (it was already done at three quarters), the pulse wave and OSC MIX sit at the Rev2's levels, FINE TUNE is finer
- Filter envelope: ENV AMOUNT reaches further, ATTACK and DECAY have the Rev2's times and curve; the amplifier's long DECAYs are faster; FILTER VELOCITY opens further
- RESONANCE sits in the sound as on the hardware: turned up, it no longer pushes the oscillators down (within about 1 dB of the recordings, it was 4)
- The filter's RELEASE and envelope 3 now run on the same times as the filter's DECAY
- Fix: VCM now reaches the envelopes too - every voice's attack, decay and release a touch different, as on real voice cards
- Fix: ECO quality tunes the filter as HIGH does (it was up to a semitone sharp near the top)
- Chorus: the Rev2's rate and twice the depth at the top
- Your own programs and projects keep their sound: their knobs are moved over when they load. Automation drawn in the DAW and projects saved on an MPC are not, so check those by ear

## 2.6
- Fix: the echo no longer chirps when its TIME is thrown from one end to the other, and the first echo after a program change is in tune at once. <!-- no-announce -->

## 2.5
- The window opens smaller the first time: at most 70 % of the screen, so it fits inside a DAW's own frame; a size you have set yourself stays as it is <!-- no-announce -->

## 2.4
- MIDI Learn keeps the channel: the same CC on two channels can drive two controls (CH1 CC45 and CH2 CC45); CCs learned before still answer on every channel <!-- no-announce -->
- Fix: a knob turned with the mouse wheel just before the window closes no longer loses its automation in the DAW <!-- no-announce -->

## 2.3
- Init Patch: OSC MIX starts all the way at osc 1, so the init sound is one clean oscillator instead of two phasing

## 2.2
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 2.1
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 2.0
- Version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 1.11
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 1.10.24
- Fix (Mac): the WRITE name field takes spaces and Cmd+V paste in Reaper

## 1.10.23
- Sound: a new REVERB - a smooth, dense hall in place of the grainy, metallic one: a click turns into a wash at once, no ringing tones in the tail, wide stereo; TIME and COLOUR as before, the same level, so your patches keep their balance.
- Sound: the DISTORTION rebuilt - tube-like and asymmetric, the bass kept round and the highs without fizz, computed at four times the rate so even full gain stays clean of digital hash.

## 1.10.22
- New look: the panel is closer to the hardware now and wider, nothing squeezed - mahogany side cheeks, white silkscreen frames, tall fluted knobs with a turned aluminium cap, the display behind glass.

## 1.10.21
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 1.10.20
- New: VCM key follow - every voice card now has its own slight tuning scale, spot on at middle C and drifting a few cents sharp or flat towards the ends of the keyboard, like the expo converters on a real voice card. Thanks to Sliper for the push.
- Sound: the SIGNATURE programs get their analogue feel from the voice cards now - Osc Slop down to a third, VCM up.

## 1.10.19
- MPC: a fresh picture of the OSC page for the catalog. <!-- no-announce -->

## 1.10.18
- Fix: FX could stay silent after picking another effect while FX was off; it now switches right away

## 1.10.17
- Mac: the download is back (the previous version was released without it). <!-- no-announce -->

## 1.10.16
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->
- Fix: program changes no longer click for a moment; MPE no longer switches itself on after a stuck note; MIDI Learn now writes clean automation; a project keeps its program by name. <!-- no-announce -->
- Fix: COMPARE could crash with a project whose user program is missing on this computer; switching FX TYPE no longer causes dropouts at small buffers. <!-- no-announce -->

## 1.10.15
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 1.10.14
- Sound: more analogue across the board - the oscillators now drift slowly like real VCOs (a gentle wander every few seconds instead of a fast wobble), the mixer runs hot with a touch of even harmonics, and a new output stage keeps big chords clean: a limiter rides the level instead of clipping, a little low-end weight, and shrill highs are tamed. Your patches keep their own character. <!-- no-announce -->
- VCM (voice cards) now on by default (60 %), so every voice has its own small character, as on the analogue original. <!-- no-announce -->

## 1.10.13
- MIDI Learn in the plugin itself: right click on a control, "MIDI Learn", move a knob on your controller - works in every DAW (Ableton too) and the Standalone; "Forget MIDI" removes it; saved with the project <!-- no-announce -->

## 1.10.12
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 1.10.11
- SysEx import removed: this is an instrument of its own, not an emulator of the hardware. Programs you imported before stay with your own programs <!-- no-announce -->

## 1.10.10
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 1.10.9
- Smoother filter knobs (two smoothing stages, so DAW automation and the knob's steps glide without stairs) <!-- no-announce -->

## 1.10.8
- MPE now switches itself on as soon as an MPE controller plays (or sends its MPE message) - no setting needed. The MPE switch still forces it on. <!-- no-announce -->

## 1.10.7
- UNISON: playing fast with overlapping keys no longer strikes extra notes when a key is let go <!-- no-announce -->

## 1.10.6
- Fix: SysEx import now maps Rev2 modulation destinations correctly (mod matrix, LFOs, Env 3, controllers were off by one slot)

## 1.10.5
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 1.10.4
- Your own presets come back: sounds saved in another place (an older name of the plugin's folder, or Documents/AppData when one of them was blocked on a start) are gathered once into your presets, folders included; nothing is overwritten or deleted <!-- no-announce -->

## 1.10.3
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 1.10.2
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 1.10.1
- Your own presets can live in folders now: every subfolder of your preset folder (Bass, Pluck, Pads ...) shows up as its own category in the preset menu <!-- no-announce -->

## 1.10.0
- A fresh start: the factory is now the INIT PATCH plus three SIGNATURE sounds to learn from - MIDNIGHT ENGINE (pad), COLD FUSION BRASS (poly) and SUBWAY PRESSURE (bass). REEVES is an instrument to learn, not a preset dispenser
- Already had REEVES? Your own programs stay right where they are, and the old factory programs (plus seven more new SIGNATURE sounds: IRON CATHEDRAL, BLACK BLOOM, SYNC RUNNER, HALO STRINGS, NEON STEPS, AURORA DRIFT, TECTONIC) are kept for you in Programs/Legacy
- New players get a short welcome card on the first start: start from INIT, learn from the SIGNATURE sounds, share your best sound on Discord - the Preset of the Month ships in the next update
- Reverb: a new hall - dense, wide and smooth, no more springy, metallic ring. TIME and COLOUR work as before.
- Mod matrix: the display shows the whole slot at once - source, amount, destination. Click a line to pick it, drag the amount up and down (Shift for fine, double-click for 0), a plain click opens the list.
- Panel: OSC SYNC sits between the two SHAPE buttons instead of squeezed between the knob rows; the LFO wave list no longer touches the FREQUENCY knob.

## 1.9.0
- New: HW LINK for your real Prophet Rev2 (the button under the name). Choose its MIDI ports and CONNECT, then GET the sound being played, a program, a bank or all of them into a library (Documents/REEVES/Hardware Library, one .syx per sound, exactly as the Rev2 sent it). LOAD a sound into REEVES, PLAY it on the Rev2, or WRITE it into one of its programs.
- New: FOLLOW - turn a knob in REEVES and the Rev2 turns with it (NRPN, both layers). On the Rev2, set GLOBAL > MIDI Param Receive to NRPN (or All) and MIDI SysEx on.
- REEVES' sound sent to the Rev2 keeps everything of the Rev2's own sound that REEVES does not know.

## 1.8.2
- MPE: switch it on in the program menu - each note its own pitch bend (48 semitones), pressure and slide (CC 74); saved with the project

## 1.8.1
- Panel tidied: the display in the middle, the buttons in two straight rows (LIGHT and HQ moved beside GLOBAL, VOICES is one button: lit = 16 voices), the name and the tag lined up with them, all labels in capitals; the LFO shape list clear of its frame, CLK SYNC and KEY SYNC with room beside the knobs.
- All LEDs and lit buttons in cyan, one colour across the panel.

## 1.8.0
- New: VCM (MISC PARAMS > VCM, also on the phone): every voice gets its own small, fixed character - an oscillator a few cents off, a filter a little brighter or darker, envelopes a shade quicker or slower - like a real instrument built from voice cards. 0 = off, so existing sounds stay as they are.
- The ? now sits right beside PHONE, and Section zoom can be switched on or off there (off by default).

## 1.7.21
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 1.7.20
- Tests: the click test also moves the drives and the distortion. <!-- no-announce -->

## 1.7.19
- Fix: no more click when you switch an effect on (most clearly the chorus): it fills before it is heard, then fades in.
- Tests: a click test (a wave, the effect on/off, its type, a cutoff jump while a chord sounds) and a NaN test with every parameter at random run on every build. <!-- no-announce -->

## 1.7.18
- Type a value: Cmd-click (Ctrl-click on Windows/Linux) a knob or fader, type the number (units as shown: k, Hz, ms, s ...) or a switch's setting, Enter. Esc or a click elsewhere closes the box.

## 1.7.17
- Fix: a note-on that simply comes twice (with one note-off) no longer leaves the note hanging. <!-- no-announce -->

## 1.7.16
- Fix: chord changes written in the DAW keep every note - a note shared by both chords (its new start arriving before the old end) no longer drops out of the arpeggio or gets cut.

## 1.7.15
- Fix: no more hanging notes when you change the program while holding keys (e.g. to a program with the arpeggiator or unison on, or back). Letting go of the keys now always ends the notes.

## 1.7.14
- Tests: the amp envelope's longest release is checked on every build. <!-- no-announce -->

## 1.7.13
- Fix: the PHONE remote no longer shows a Seq switch - a leftover of the removed sequencer.

## 1.7.12
- Fix: Seq 1-4 are gone from the mod sources list - they were leftovers of the removed sequencer. Old programs still load as before. (Thanks Chalisque for the hint!)

## 1.7.11
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)

## 1.7.10
- Lit buttons now glow cyan instead of red.

## 1.7.9
- New badge: REEVES in wide, forward-leaning chrome capitals with three amber speed lines, centred in its block; LIGHT and GRAPHICS HQ centred above it.
- The 8 / 16 Voices labels now sit exactly beside their LEDs.
- The black panel looks like real powder coat: a fine, even grain of two sizes with tiny glints where the light catches it.
- The panel is nearly new now (a little dust, no worn rings, no reflection streak) and the lamp lays a soft pool of light on it.
- Every knob cap its own: a shade brighter or duller, its light bar wider or finer, here and there a fingerprint or a speck of dust.

## 1.7.8
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 1.7.7
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 1.7.6
REEVES gets its own look:
- Its own lettering for the name and the voices, amber accents on the section frames.
- End cheeks of dark brushed aluminium instead of wood.
- The hardware's jack labels along the top are gone (a plugin has no jacks).

## 1.7.5
<!-- no-announce -->
- A preset has a new name (same sound): Orakel Strings.

## 1.7.4
- Larger print for the LED lists (LFO shapes, oscillator waves, LOW SPLIT, voices) and the top row, easier to read, also on a 1080p screen.

## 1.7.3
<!-- no-announce -->
- Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

More of the real Rev2, from Dafonk's recordings - thank you!
- The amplifier envelope: ATTACK has the Rev2's times and its rounded curve (50 % about 0.4 s, full about 14 s).
- RELEASE has the Rev2's times (a short tail at 0, about 0.75 s in the middle, very long at the top); DECAY follows the same law. Your own sounds with a mid-range amp release ring out longer than before; the factory sounds keep their times.
- CHORUS: its slow half measured too - at 0 it sweeps once in about 22 seconds, at 25 % about once every two seconds.

## 1.7.1
More of the real Rev2, from measurements Dafonk made on his Rev2 - thank you!
- LFO RATE now runs like the Rev2's (about 0.05 Hz to 250 Hz, a semitone a step above 100). Slow settings are faster than before; the factory sounds keep their speeds.
- DELAY MONO (up to 1.45 s), DDL STEREO (up to 0.73 s) and BBD DELAY (0.19 to 1.49 s) have the Rev2's times, and their echoes its tone.
- CHORUS as on the Rev2: a triangle sweep, left and right in opposite directions, the Rev2's speeds and depth.

## 1.7.0
A new look for the panel, closer to the real Rev2:
- The knobs as on the Rev2: tall fluted black bodies with a turned aluminium cap and a polished edge, each one a little different (rendered pixel by pixel, with real shadows).
- The buttons as on the desktop module: black caps with their moulded grid; lit they glow red.
- Much less wear: a looked-after instrument, a little dust in the corners, fine hairlines only where the light catches them.
- LIGHT (top strip): five scenes (STUDIO, DAYLIGHT, EVENING, STAGE, NIGHT), drag the lamp anywhere, WARM / COOL and SOFT / HARD; in a dark room the LEDs and lit buttons glow. Remembered.
- GRAPHICS HQ (top strip): lit, the finest rendering; off, lighter for slower computers. Remembered.
- Larger small print on the panel.
## 1.6.1
Fixed: moving CUTOFF or RESONANCE quickly from the phone (or with a controller or automation) no longer crackles while chords are playing - the filter now glides smoothly between the steps. On the phone page, late Wi-Fi messages can no longer make a control jump back.
Also: big chords with the filter wide open are gently rounded off just below full scale instead of clipping the output.

## 1.6.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 1.5.1
The filter now behaves like the real Rev2's, based on measurements a user made on his Rev2 - thank you!
- RESONANCE (4-pole) builds up like the Rev2's: gentle in the lower half, then rising steeply; the filter sings on its own only right at the top.
- RESONANCE in 2-pole mode is now only a slight lift, as on the Rev2.
- The filter envelope's ATTACK and DECAY have the Rev2's measured times and curves (the decay falls more evenly; at its longest it is about 2 s).
- ENV AMOUNT reaches as far as the Rev2's (0.96 semitone a step). The factory sounds keep their sweeps.
- Imported Rev2 SysEx programs get the right cutoff (they were too dark before).

## 1.5.0
New: PHONE REMOTE. Click PHONE under MISC PARAMS, switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets layer A's filter, both envelopes and character, Arp / Seq / Unison, glide, HOLD, PANIC and the programs - nothing to install. Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 1.4.1
<!-- no-announce -->
New: a Mac installer (.pkg). Double-click it and the VST3, the AU and the standalone app go into the right folders - no copying and no Terminal (xattr) step any more. The first time, macOS asks once: System Settings -> Privacy & Security -> Open Anyway. Under Customize you can leave parts out.
Based on the installer Adrian Dantas (github.com/adriandantas) built for HYDRATE - thank you!

## 1.4.0
New: section zoom. Click a section's name (OSCILLATORS or LOW-PASS FILTER; a small magnifier shows under the mouse) and that section fills the window, sharp and fully playable - handy on small screens and laptops. The X, ESC, a click beside it or on its name again brings back the whole panel. (The MPC version stays as it is.)

## 1.3.0
Sharing sounds made easy: the WRITE window has two new buttons.
- **Folder** opens the folder with your own programs in Explorer, Finder or the file manager.
- **Import...** takes in programs from someone else: pick one or more `.reeves` files, or a `.zip` of them. They show up in the list right away; a program you already have is not replaced. A zip goes in as a bank of its own (a folder named after the zip).

## 1.2.2
After saving a sound of your own, the plugin now stays on it (before, Cubase, FL Studio and other VST3 hosts switched to another patch, so the new one had to be loaded again).

## 1.2.1
The factory sounds re-voiced for the new oscillators:
- Basses and leads with SUB OCTAVE get their low end back (the sub is quieter since 1.2.0, so it's turned up).
- All 32 sounds evened out in level, so none jumps out when you step through them.
- Split points shown as Cubase names notes: LOW SPLIT's POINT starts on C3 (note 60), as does Split A|B (both used to say C4 for the same note on some screens).
- More Rev2 character: Rev Pad and Warm Strings now have the Rev2's slowly moving saw (an LFO on SHAPE MOD), Brass Section a bit of reedy bite from oscillator 2's SHAPE MOD.

## 1.2.0
The oscillators re-voiced from recordings of a real Prophet Rev2 (thanks to the user who recorded 600 notes of his Rev2):
- SHAPE MOD now works as on the Rev2: at 0 every shape is the plain wave; turned up, a pulse of that width is added - the saw gets a second drop that moves through the wave, triangle and saw+tri a moving step, and PULSE goes from a thin needle through about square to a needle the other way.
- SAW + TRI has the Rev2's own lopsided shape.
- The SUB OCTAVE is about 10 dB quieter, as on the Rev2.
- Imported Rev2 programs (.syx) now sound much closer to the originals. The factory programs are re-voiced to sound as before; your own saved sounds that use SHAPE MOD may sound different.

## 1.1.6
New: REEVES for Linux - VST3, LV2 and a standalone app (64-bit, built on Ubuntu 22.04). Checked with pluginval like the Windows version.

## 1.1.5
The window opens as large as you left it - also after closing and reopening the DAW (before, it came back at the smallest size). A new instance starts at the size you used last.
Saving your own sounds fixed: the save window now opens inside the plugin (before, it could open hidden behind the DAW's plugin window, so nothing got saved). If Windows keeps apps out of the Documents folder, your sounds are saved in AppData instead. A failed save now says so.

## 1.1.4
(see the release page on GitHub)
