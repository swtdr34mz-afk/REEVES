# HANDOFF – REEVES

**Stand (23.12.2026):** 2.6 ist draußen. Branch `rev2-measures3` (PR mit `test` + `hold`): Engine nach neuen Rev2-Messungen von Dafonk.
- Übernommen: Cutoff (ein Halbton pro Schritt), Resonanz 4-Pol, Key Amount ab Note 0, Env Amount, Attack/Decay der Filter-Hüllkurve,
  Filter Velocity, langes Amp-Decay, SHAPE MOD, Pulspegel, OSC MIX, Fine Tune, Chorus (Tempo/Tiefe), zwei SysEx-Fehler (Seq-Ziele, Layer-B-Ende).
- Alte Sounds: `toMeasured()` in `dsp/Presets.cpp` rechnet Werkssounds, User-Presets und DAW-Projekte (Programm-Version 1) um.
  43 Sounds alt/neu verglichen: Pegel im Median +0,4 dB (-2,6 bis +2,8), Klangfarbe 0,5 dB.
- NICHT umgerechnet: gezeichnete Automation in der DAW, gespeicherte MPC-Projekte.

**Offen:**
1. Freigabe nach dem Anhören der Testversion (Label `hold` weg; `test` weg, damit Mac und Linux vor dem Mergen bauen).
2. Hall: Dafonks Messung (Hall höchstens ca. 4,5 s, 6,5 dB leiser, COLOUR als Filter dahinter) ist bewusst NICHT drin – Entscheidung offen.
3. MPC: alte MPC-Projekte beim Laden umrechnen (`loadExtraState`, Kennung `RVS1`) oder Hinweis in die Notizen.
4. Ungemessen: Filter 2-Pol, Amp-Attack, Sustain/Release/Delay der Filter-Hüllkurve, Sub, Noise, Sync, Slop; Resonanz ab 110 weicht bei einzelnen Obertönen 8–12 dB ab.
5. WRITE-Dialog-Fix (Mac/Reaper) in die anderen Synths, sobald der Melder ihn bestätigt.

**Entscheidungen:** Leuchttasten bleiben Cyan. Dafonks zweiter Chorus und seine Grafiken kommen nicht in REEVES.
Hörproben nur mit der echten Engine, nie mit selbstgebautem Testsignal.

**Befehle:** Tests: `cmake -S tests -B build-tests && cmake --build build-tests && build-tests/engine_tests`
