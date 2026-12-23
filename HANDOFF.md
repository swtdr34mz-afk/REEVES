# HANDOFF – REEVES

**Stand (23.12.2026):** 2.6 ist draußen. Branch `rev2-measures3` (PR mit `test` + `hold`): Engine nach neuen Rev2-Messungen von Dafonk.
- Übernommen: Cutoff (ein Halbton pro Schritt), Resonanz 4-Pol, Key Amount ab Note 0, Env Amount, Attack/Decay der Filter-Hüllkurve,
  Filter Velocity, langes Amp-Decay, SHAPE MOD, Pulspegel, OSC MIX, Fine Tune, Chorus (Tempo/Tiefe), zwei SysEx-Fehler (Seq-Ziele, Layer-B-Ende).
- Dazu nachgemessen (Filterfahrten der Aufnahme, Oberton für Oberton): 4-Pol neu abgestimmt (`RESO_K`, `RESO_UP`, `F4_IN`, `F4_FB`, `ota`):
  Fehler bei voller Resonanz 4,4 -> 1,4 dB, bei 18/32/63 0,5/0,8/1,3 dB. VCM wirkt jetzt auf die Hüllkurven, ECO stimmt wie HIGH.
- ANNAHME, nicht gemessen: Filter-Release und Env 3 nach demselben Zeitgesetz wie Filter-Decay (Amp-Decay/-Release tun das am Rev2 auch).
- Alte Sounds: `toMeasured()` in `dsp/Presets.cpp` rechnet Werkssounds, User-Presets und DAW-Projekte (Programm-Version 1) um.
  43 Sounds alt/neu verglichen: Pegel im Median +0,4 dB (-2,6 bis +2,8), Klangfarbe 0,5 dB.
- NICHT umgerechnet: gezeichnete Automation in der DAW, gespeicherte MPC-Projekte.

**Offen:**
1. Freigabe nach dem Anhören der Testversion (Label `hold` weg; `test` weg, damit Mac und Linux vor dem Mergen bauen).
2. Hall: Dafonks Messung (Hall höchstens ca. 4,5 s, 6,5 dB leiser, COLOUR als Filter dahinter) ist bewusst NICHT drin – Entscheidung offen.
3. MPC: alte MPC-Projekte beim Laden umrechnen (`loadExtraState`, Kennung `RVS1`) oder Hinweis in die Notizen.
4. Ungemessen (Aufnahmen nötig): Filter 2-Pol, Amp-Attack, Filter-Attack/-Decay unter 64, Filter-Release, Env 3, Delay, Sub, Noise, Sync, Slop.
   PROBLEM 12 hat denselben VCM-Fehler (`v.vcmEnv` nur beim Delay in `envChunk`).
5. WRITE-Dialog-Fix (Mac/Reaper) in die anderen Synths, sobald der Melder ihn bestätigt.

**Entscheidungen:** Leuchttasten bleiben Cyan. Dafonks zweiter Chorus und seine Grafiken kommen nicht in REEVES.
Hörproben nur mit der echten Engine, nie mit selbstgebautem Testsignal.

**Befehle:** Tests: `cmake -S tests -B build-tests && cmake --build build-tests && build-tests/engine_tests`
