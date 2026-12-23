# HANDOFF – REEVES

**Stand (23.12.2026):** Version 2.6 ist draußen, keine offenen PRs.
Erledigt seit dem letzten Handoff:
- SysEx-Import: Rev2-Modulationsziele (Mod-Matrix, LFOs, Env 3, Controller) waren um einen Platz verrutscht – behoben (PR #61). Gleicher Fehler in PROBLEM 12 behoben (dort PR #41).
- FX blieb stumm, wenn bei ausgeschaltetem FX ein anderer Effekt gewählt wurde – behoben (PR #80).
- Mac/Reaper: WRITE-Namensfeld nahm keine Leerzeichen und kein Cmd+V – Dialog öffnet auf dem Mac jetzt als eigenes Fenster (PR #87).

**Offen / nächster Schritt:**
1. Neue Aufnahmen und Auswertungen eines Rev2-Besitzers (mit Kamera aufgenommen, eventuell neuer Weg, um ans Original ranzukommen). Die Dateien liegen NICHT im Repo: im neuen Chat neu schicken. Dann auswerten und mit der Engine vergleichen (Filter-Cutoff/Key-Amount, Hüllkurven, Oszillatoren), Abweichungen messen statt schätzen.
2. Cutoff-Kalibrierung nach Rev2-SysEx-Import (Formel in `dsp/Rev2Syx.cpp`, Zeile mit `L_CUTOFF`): absoluter Offset zum echten Rev2 nie gemessen. Die neuen Aufnahmen können das klären.
3. WRITE-Dialog-Fix für Mac auch in den anderen Synths ausrollen, sobald der Melder bestätigt, dass er in REEVES klappt (Sammelrunde, Pakete von ca. 10 Repos).
4. Hörproben nur mit der echten Engine machen (Engine + Fx, loudnorm), nie mit selbstgebautem Testsignal.

**Entscheidungen:**
- Leuchttasten bleiben Cyan.
- Updates erst auf Homepage/P0RT4L/Discord, wenn der Release alle Plattform-Dateien hat.

**Befehle:**
- Stand holen: `git fetch -q --depth=5 origin +main:refs/remotes/origin/main && git submodule update --init --depth=1`
- Offene PRs: `gh api "repos/swtdr34mz-afk/REEVES/pulls?state=open" --jq '.[]|[.number,.title]|@tsv'`
