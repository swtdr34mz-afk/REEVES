/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (REEVES) */
/* REEVES' engine tests, without JUCE: every factory program at 44.1, 48 and 96 kHz (no NaN, no runaway, sound
 * where there should be, silence after), every effect type, both filters, unison, the arp, both sequencers, any
 * buffer size the same, 8 and 16 voices, the CPU. A failure exits non-zero. */
#include "Engine.h"
#include "Presets.h"
#include "stereo_check.h"
#include "Rev2Syx.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include <cstring>

using namespace rv;
static int fails = 0;
#define CHECK(c, ...)                                                                                                   \
    do {                                                                                                                \
        if (!(c)) {                                                                                                     \
            std::printf("FAIL: " __VA_ARGS__);                                                                          \
            std::printf("\n");                                                                                          \
            fails++;                                                                                                    \
        }                                                                                                               \
    } while (0)

struct Stats {
    float peak = 0, rms = 0;
    bool nan = false;
};
static Stats run(Engine &e, int frames, int block = 256)
{
    std::vector<float> L(block), R(block);
    Stats s;
    double sum = 0;
    int done = 0;
    while (done < frames) {
        int n = std::min(block, frames - done);
        e.render(L.data(), R.data(), n);
        for (int i = 0; i < n; i++) {
            if (!std::isfinite(L[i]) || !std::isfinite(R[i]))
                s.nan = true;
            s.peak = std::max(s.peak, std::max(std::fabs(L[i]), std::fabs(R[i])));
            sum += L[i] * L[i] + R[i] * R[i];
        }
        done += n;
    }
    s.rms = (float)std::sqrt(sum / (2.0 * frames));
    return s;
}

static void chord(Engine &e, bool on)
{
    const int notes[4] = {48, 55, 60, 64};
    for (int n : notes)
        on ? e.noteOn(n, 0.8f) : e.noteOff(n);
}

int main()
{
    /* UNISON, played fast and overlapping: one strike per key pressed, none when a key is let go
       (it used to strike again on each key let go: fast lines got extra notes trailing behind) */
    {
        static Engine u;
        u.prepare(48000.0);
        u.panic();
        Program pu = FACTORY[0];
        pu.layer[0][L_UNISON] = 1;
        pu.layer[0][L_KEY_MODE] = KM_LAST_R;
        u.setProgram(pu);
        u.setVoices(16);
        const long s0 = u.voiceStarts(0);
        static float bl[48], br[48];
        auto run_ = [&](int frames) { for (int f = 0; f < frames; f += 48) u.render(bl, br, 48); };
        const int line[6] = {48, 50, 52, 53, 55, 57};
        for (int i = 0; i < 6; i++) {
            u.noteOn(line[i], 0.8f);
            run_(2400);
            if (i > 0)
                u.noteOff(line[i - 1]);          /* (legato: the last key let go after the next one) */
            run_(2400);
        }
        u.noteOff(line[5]);
        run_(24000);
        const long strikes = u.voiceStarts(0) - s0;
        CHECK(strikes <= 6, "unison played fast: %ld strikes for 6 keys", strikes);
    }

    /* the factory: INIT PATCH + three SIGNATURE sounds; the old programs kept as LEGACY */
    CHECK(NFACTORY == 4 && std::strcmp(FACTORY[0].name, "Init Patch") == 0, "factory: %d, first %s", NFACTORY, FACTORY[0].name);
    CHECK(FACTORY[0].layer[0][L_OSC_MIX] == 0 && FACTORY[0].layer[1][L_OSC_MIX] == 0, "the init patch plays osc 1 alone");
    CHECK(NLEGACY > 16, "legacy: %d", NLEGACY);
    std::vector<Program> ALL(FACTORY, FACTORY + NFACTORY);
    ALL.insert(ALL.end(), LEGACY, LEGACY + NLEGACY);
    /* every factory program, three rates */
    const double rates[3] = {44100.0, 48000.0, 96000.0};
    for (double sr : rates)
        for (int p = 0; p < (int)ALL.size(); p++) {
            Engine e;
            e.prepare(sr);
            e.setProgram(ALL[p]);
            e.host(false, 0.0, 120.0, false);
            chord(e, true);
            Stats a = run(e, (int)(sr * 1.5));
            chord(e, false);
            Stats b = run(e, (int)(sr * 1.0));
            CHECK(!a.nan && !b.nan, "%s @%g: NaN", ALL[p].name, sr);
            CHECK(a.peak < 4.0f, "%s @%g: peak %.2f", ALL[p].name, sr, a.peak);
            CHECK(a.rms > 0.003f, "%s @%g: too quiet (rms %.4f)", ALL[p].name, sr, a.rms);
            if (sr == 44100.0)
                std::printf("  %-20s peak %.2f rms %.3f\n", ALL[p].name, a.peak, a.rms);
        }
    /* every effect, the filter both ways, resonance at the top */
    for (int fx = 0; fx < NFXTYPE; fx++)
        for (int pole = 0; pole < 2; pole++) {
            Engine e;
            e.prepare(48000.0);
            Program p;
            programInit(p);
            p.layer[0][L_FX_ON] = 1;
            p.layer[0][L_FX_TYPE] = (int16_t)fx;
            p.layer[0][L_FX_MIX] = 127;
            p.layer[0][L_FX_P1] = 200;
            p.layer[0][L_FX_P2] = 127;
            p.layer[0][L_POLE4] = (int16_t)pole;
            p.layer[0][L_RESO] = 127;
            p.layer[0][L_CUTOFF] = 80;
            e.setProgram(p);
            chord(e, true);
            Stats a = run(e, 48000 * 2);
            chord(e, false);
            Stats b = run(e, 48000 * 3);
            CHECK(!a.nan && !b.nan, "fx %s pole %d: NaN", FXTYPE_NAME[fx], pole);
            CHECK(a.peak < 6.0f && b.peak < 6.0f, "fx %s pole %d: peak %.2f / %.2f", FXTYPE_NAME[fx], pole, a.peak, b.peak);
        }
    /* the 4-pole sings at full resonance with nothing in */
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        p.layer[0][L_O1_SHAPE] = p.layer[0][L_O2_SHAPE] = SH_OFF;
        p.layer[0][L_RESO] = 127;
        p.layer[0][L_CUTOFF] = 30;             /* (90 on note 60: KEY AMOUNT counts from note 0) */
        p.layer[0][L_KEYAMT] = 64;
        p.layer[0][L_NOISE] = 2;
        e.setProgram(p);
        e.noteOn(60, 1.0f);
        Stats a = run(e, 44100 * 2);
        std::printf("  self-oscillation: peak %.2f rms %.3f\n", a.peak, a.rms);
        CHECK(a.rms > 0.02f, "the 4-pole does not self-oscillate (rms %.4f)", a.rms);
    }
    /* ... and not at half resonance (measured on the Rev2: it sings at 110, not at 63) */
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        p.layer[0][L_O1_SHAPE] = p.layer[0][L_O2_SHAPE] = SH_OFF;
        p.layer[0][L_RESO] = 63;
        p.layer[0][L_CUTOFF] = 30;
        p.layer[0][L_KEYAMT] = 64;
        p.layer[0][L_NOISE] = 2;
        e.setProgram(p);
        e.noteOn(60, 1.0f);
        run(e, 44100);
        Stats a = run(e, 44100);
        std::printf("  resonance 63: rms %.4f\n", a.rms);
        CHECK(a.rms < 0.01f, "the 4-pole sings already at resonance 63 (rms %.4f)", a.rms);
    }
    /* ... but at 110 it does, at the cutoff's frequency: a semitone a step, 84 is middle C (measured on the Rev2) */
    {
        Engine e;
        e.prepare(48000.0);
        Program p;
        programInit(p);
        p.layer[0][L_O1_SHAPE] = p.layer[0][L_O2_SHAPE] = SH_OFF;
        p.layer[0][L_RESO] = 110;
        p.layer[0][L_CUTOFF] = 84;
        p.layer[0][L_NOISE] = 2;
        e.setProgram(p);
        e.noteOn(60, 1.0f);
        run(e, 48000);
        std::vector<float> L(48000), R(48000);
        e.render(L.data(), R.data(), 48000);
        int ups = 0;
        double sq = 0.0;
        for (int i = 1; i < 48000; i++) {
            ups += L[i - 1] < 0.0f && L[i] >= 0.0f;
            sq += (double)L[i] * L[i];
        }
        std::printf("  resonance 110, cutoff 84: %d Hz, rms %.4f\n", ups, std::sqrt(sq / 48000.0));
        CHECK(std::sqrt(sq / 48000.0) > 0.02 && ups > 247 && ups < 278, "the whistle at cutoff 84: %d Hz", ups);
    }
    /* KEY AMOUNT counts from note 0, ENV AMOUNT opens 1.26 semitone a step (both measured on the Rev2): each brings the
     * whistle from below to 84, middle C */
    for (int which = 0; which < 2; which++) {
        Engine e;
        e.prepare(48000.0);
        Program p;
        programInit(p);
        p.layer[0][L_O1_SHAPE] = p.layer[0][L_O2_SHAPE] = SH_OFF;
        p.layer[0][L_RESO] = 110;
        p.layer[0][L_NOISE] = 2;
        if (which == 0) {
            p.layer[0][L_CUTOFF] = 24;         /* (+ 60 of note 60) */
            p.layer[0][L_KEYAMT] = 64;
        } else {
            p.layer[0][L_CUTOFF] = 34;         /* (+ 40 x 1.26, the envelope held at its top) */
            p.layer[0][L_FENV_AMT] = 40;
            p.layer[0][L_FSUS] = 127;
        }
        e.setProgram(p);
        e.noteOn(60, 1.0f);
        run(e, 48000);
        std::vector<float> L(48000), R(48000);
        e.render(L.data(), R.data(), 48000);
        int ups = 0;
        for (int i = 1; i < 48000; i++)
            ups += L[i - 1] < 0.0f && L[i] >= 0.0f;
        const char *what = which == 0 ? "key amount" : "env amount";
        std::printf("  %s to cutoff 84: %d Hz\n", what, ups);
        CHECK(ups > 247 && ups < 278, "%s: the whistle at %d Hz", what, ups);
    }
    /* the filter envelope's attack takes the Rev2's measured time (ATTACK 64: at the top in 0.63 s) */
    {
        Engine e;
        e.prepare(48000.0);
        Program p;
        programInit(p);
        p.layer[0][L_CUTOFF] = 40;             /* (about 20 Hz) */
        p.layer[0][L_RESO] = 0;
        p.layer[0][L_FENV_AMT] = 40;           /* (38 semitones: up to about 185 Hz) */
        p.layer[0][L_FATT] = 64;
        p.layer[0][L_FSUS] = 127;
        p.layer[0][L_ASUS] = 127;
        p.layer[0][L_AATT] = 0;
        e.setProgram(p);
        e.noteOn(36, 1.0f);
        Stats early = run(e, 1920);              /* the first 40 ms */
        run(e, 48000 * 3 / 10 - 1920);
        Stats late = run(e, 4800);               /* 300..400 ms */
        run(e, 48000);
        Stats open = run(e, 4800);
        std::printf("  filter attack 50 %%: rms %.4f -> %.4f -> %.4f\n", early.rms, late.rms, open.rms);
        CHECK(early.rms < 0.5f * late.rms && late.rms > 0.6f * open.rms, "filter attack time (rms %.4f %.4f %.4f)",
              early.rms, late.rms, open.rms);
    }
    /* eight notes, the filter swept wide open and shut in big steps (a phone, a controller): never past full scale */
    {
        Engine e;
        e.prepare(48000.0);
        Program p;
        programInit(p);
        p.layer[0][L_RESO] = 100;
        e.setProgram(p);
        const int notes[8] = {48, 52, 55, 60, 64, 67, 72, 76};
        for (int nt : notes)
            e.noteOn(nt, 1.0f);
        float L[64], R[64], pk = 0.0f;
        for (int b = 0; b < 48000 * 2 / 64; b++) {
            int sb = (b / 30) * 30;
            float t = (float)(sb % 600) / 600.0f, tri = t < 0.5f ? t * 2.0f : 2.0f - t * 2.0f;
            e.setParam(0, L_CUTOFF, (int)(20.0f + 144.0f * tri));
            e.render(L, R, 64);
            for (int i = 0; i < 64; i++)
                pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i])));
        }
        std::printf("  eight notes swept: peak %.3f\n", pk);
        CHECK(pk <= 1.0f, "the output goes past full scale (%.3f)", pk);
    }
    /* any buffer size: the same samples */
    {
        Engine a, b;
        a.prepare(44100.0);
        b.prepare(44100.0);
        a.setProgram(LEGACY[LEGACY_OLD + 1]);
        b.setProgram(LEGACY[LEGACY_OLD + 1]);
        chord(a, true);
        chord(b, true);
        std::vector<float> L1(44100), R1(44100), L2(44100), R2(44100);
        a.render(L1.data(), R1.data(), 44100);
        int done = 0, sizes[5] = {1, 7, 64, 333, 1000}, k = 0;
        while (done < 44100) {
            int n = std::min(sizes[k++ % 5], 44100 - done);
            b.render(L2.data() + done, R2.data() + done, n);
            done += n;
        }
        float diff = 0;
        for (int i = 0; i < 44100; i++)
            diff = std::max(diff, std::fabs(L1[i] - L2[i]));
        CHECK(diff < 1e-6f, "the buffer size changes the sound (%.3g)", diff);
    }
    /* unison 16, chord memory, the arp, both sequencers, stack and split, 8 voices */
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        p.layer[0][L_UNISON] = 1;
        p.layer[0][L_UNI_MODE] = 16;
        p.layer[0][L_UNI_DETUNE] = 8;
        e.setProgram(p);
        e.noteOn(40, 1.0f);
        Stats a = run(e, 44100);
        CHECK(e.voicesSounding() == 16, "unison 16: %d voices", e.voicesSounding());
        CHECK(!a.nan && a.peak < 6.0f, "unison: peak %.2f", a.peak);
        e.setVoices(8);
        run(e, 4410);
        CHECK(e.voicesSounding() <= 8, "8 voices: %d sound", e.voicesSounding());
        e.noteOff(40);
        run(e, 44100);
    }
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        p.layer[0][L_ARP_ON] = 1;
        p.layer[0][L_ARP_RANGE] = 2;
        p.layer[0][L_ARP_MODE] = AM_UPDOWN;
        p.layer[0][L_AREL] = 5;
        e.setProgram(p);
        e.host(false, 0.0, 120.0, false);
        chord(e, true);
        Stats a = run(e, 44100 * 2);
        CHECK(a.rms > 0.005f && !a.nan, "arp: rms %.4f", a.rms);
        chord(e, false);
        run(e, 44100);
        CHECK(e.voicesSounding() == 0, "arp: %d voices after", e.voicesSounding());
        /* the next chord shares a note, its note-on before the old note-off (a DAW): the note stays in the arpeggio */
        chord(e, true);
        run(e, 44100 / 2);
        e.noteOn(60, 0.8f);
        e.noteOff(60);
        for (int n : {48, 55, 64})
            e.noteOff(n);
        run(e, 44100);
        CHECK(e.voicesSounding() > 0 && e.keyDown(60) == 1, "arp: a shared note dropped (%d voices)", e.voicesSounding());
        e.noteOff(60);
        run(e, 44100);
        CHECK(e.voicesSounding() == 0, "arp: %d voices after the shared note", e.voicesSounding());
        /* the arp with UNISON: each note a stack */
        p.layer[0][L_UNISON] = 1;
        p.layer[0][L_UNI_MODE] = 4;
        e.setProgram(p);
        chord(e, true);
        Stats u = run(e, 44100);
        CHECK(!u.nan && u.rms > 0.005f && u.peak < 4.0f, "arp + unison: rms %.4f peak %.2f", u.rms, u.peak);
        chord(e, false);
        run(e, 44100);
    }
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        p.layer[0][L_SEQ_TYPE] = ST_POLY;
        p.layer[0][L_AREL] = 5;
        p.seq[0].length = 4;
        for (int s = 0; s < 4; s++) {
            p.seq[0].note[s][0] = (uint8_t)(48 + s * 3 + 2);
            p.seq[0].vel[s][0] = 100;
        }
        p.seq[0].note[2][0] = PN_TIE;
        e.setProgram(p);
        e.host(false, 0.0, 120.0, false);
        e.seqPlay(0, true);
        Stats a = run(e, 44100 * 2);
        CHECK(a.rms > 0.005f, "poly seq: rms %.4f", a.rms);
        e.seqPlay(0, false);
        run(e, 44100);
        CHECK(e.voicesSounding() == 0, "poly seq: %d voices after stop", e.voicesSounding());
        /* recording */
        e.seqRecord(0, true);
        e.noteOn(60, 0.9f);
        e.noteOn(64, 0.9f);
        e.noteOff(60);
        e.noteOff(64);
        e.seqRest(0);
        e.noteOn(67, 0.9f);
        e.noteOff(67);
        e.seqRecord(0, false);
        const SeqData &s = e.seqData(0);
        CHECK(s.length == 3, "recorded length %d", s.length);
        CHECK(s.note[0][0] == 62 && s.note[0][1] == 66 && s.note[2][0] == 69, "recorded notes");
    }
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        p.layer[0][L_SEQ_ON] = 1;
        p.layer[0][L_SEQ_TYPE] = ST_GATED;
        p.layer[0][L_SEQ_D1] = MD_OSC_FREQ;
        p.layer[0][L_SEQ_D2] = MD_SLEW;
        for (int s = 0; s < 16; s++) {
            p.seq[0].gated[0][s] = (uint8_t)((s * 5) % 24);
            p.seq[0].gated[1][s] = (uint8_t)(s & 1 ? 40 : 0);
        }
        p.seq[0].gated[0][12] = GSEQ_RESET;
        e.setProgram(p);
        e.noteOn(48, 1.0f);
        Stats a = run(e, 44100 * 2);
        CHECK(a.rms > 0.005f && !a.nan, "gated seq: rms %.4f", a.rms);
        e.noteOff(48);
        run(e, 44100);
    }
    {
        Engine e;
        e.prepare(44100.0);
        Program p = LEGACY[LEGACY_OLD + 0];
        p.prog[G_LAYER_MODE] = LM_STACK;
        e.setProgram(p);
        chord(e, true);
        run(e, 4410);
        CHECK(e.voicesSounding() == 8, "stack: %d voices for 4 notes", e.voicesSounding());
        chord(e, false);
        p.prog[G_LAYER_MODE] = LM_SPLIT;
        e.setProgram(p);
        run(e, 44100 * 10);
        e.noteOn(40, 1.0f);
        e.noteOn(80, 1.0f);
        run(e, 4410);
        CHECK(e.voicesSounding() == 2, "split: %d voices", e.voicesSounding());
    }
    /* the CPU: 16 voices, both layers, effects, 10 s of audio */
    {
        Engine e;
        e.prepare(48000.0);
        Program p = LEGACY[LEGACY_OLD + 0];
        p.prog[G_LAYER_MODE] = LM_STACK;
        p.layer[0][L_FX_ON] = p.layer[1][L_FX_ON] = 1;
        p.layer[0][L_FX_TYPE] = FX_REVERB;
        e.setProgram(p);
        for (int n = 0; n < 8; n++)
            e.noteOn(40 + n * 5, 0.9f);
        auto t0 = std::chrono::steady_clock::now();
        run(e, 48000 * 10);
        double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("  CPU: 16 voices + 2 effects: %.1f %% of one core\n", s * 10.0);
    }
    /* a Rev2 SysEx program (made up here, packed as a Rev2 sends it): read back into a program */
    {
        std::vector<uint8_t> raw(2046, 0);
        raw[0] = 36; raw[2] = 60; raw[4] = 4; raw[17] = 1; raw[22] = 100; raw[23] = 64; raw[32] = 200;
        raw[53] = 80; raw[65] = 11; raw[77] = 13; raw[85] = 27; raw[93] = 3; raw[115] = 10; raw[116] = 1;
        raw[124] = 16; raw[139] = 0; raw[231] = 2; raw[232] = 64;
        raw[28] = 100; raw[33] = 127; raw[48] = 127;            /* (audible: volume, VCA env amount, sustain) */
        const char *nm = "Test Patch";
        for (int i = 0; i < 20; i++)
            raw[235 + i] = (uint8_t)(i < 10 ? nm[i] : ' ');
        raw[140] = 30; raw[141] = 126;                           /* gated track 1: one step, then its end */
        raw[256] = 60; raw[320] = 128 + 100;                     /* poly: C4 at velocity 100, then a tie */
        raw[257] = 0; raw[321] = 129;
        raw[1024 + 22] = 7;                                      /* layer B's cutoff */
        std::vector<uint8_t> sx = {0xF0, 0x01, 0x2F, 0x02, 2, 5};
        for (size_t i = 0; i < raw.size(); i += 7) {
            uint8_t ms = 0;
            for (size_t j = 0; j < 7 && i + j < raw.size(); j++)
                ms |= (uint8_t)((raw[i + j] >> 7) << j);
            sx.push_back(ms);
            for (size_t j = 0; j < 7 && i + j < raw.size(); j++)
                sx.push_back(raw[i + j] & 0x7F);
        }
        sx.push_back(0xF7);
        std::vector<uint8_t> file = {0xF0, 0x7E, 0x00, 0x06, 0x01, 0xF7};   /* other SysEx around it */
        file.insert(file.end(), sx.begin(), sx.end());
        auto got = rev2ReadSyx(file.data(), file.size());
        CHECK(got.size() == 1, "rev2 syx: %d programs", (int)got.size());
        if (got.size() == 1) {
            const Program &p = got[0].program;
            const int16_t *A = p.layer[0];
            CHECK(got[0].bank == 2 && got[0].number == 5, "rev2 syx: place");
            CHECK(std::string(p.name) == "Test Patch", "rev2 syx: name '%s'", p.name);
            CHECK(A[L_O1_FREQ] == 36 && A[L_O1_FINE] == 10 && A[L_O1_SHAPE] == 4 && A[L_SYNC] == 1, "rev2 syx: osc");
            CHECK(A[L_CUTOFF] == 100 && A[L_RESO] == 64 && A[L_FENV_AMT] == 73, "rev2 syx: filter");
            CHECK(A[L_LFO1 + LFO_FREQ] == 80 && A[L_LFO1 + LFO_DEST] == 12, "rev2 syx: lfo");
            CHECK(A[L_MOD1 + MOD_SRC] == 13 && A[L_MOD1 + MOD_AMT] == -100 && A[L_MOD1 + MOD_DST] == 3, "rev2 syx: mod");
            CHECK(A[L_FX_ON] == 1 && A[L_FX_TYPE] == FX_REVERB, "rev2 syx: fx");
            CHECK(A[L_UNI_MODE] == 17 && A[L_SEQ_TYPE] == ST_POLY && A[L_SEQ_ON] == 0, "rev2 syx: unison, seq");
            CHECK(p.prog[G_LAYER_MODE] == LM_SPLIT && p.prog[G_SPLIT_POINT] == 64, "rev2 syx: split");
            CHECK(p.layer[1][L_CUTOFF] == 7, "rev2 syx: layer B");
            CHECK(p.seq[0].gated[0][0] == 30 && p.seq[0].gated[0][1] == GSEQ_RESET, "rev2 syx: gated");
            CHECK(p.seq[0].note[0][0] == 62 && p.seq[0].vel[0][0] == 100 && p.seq[0].note[1][0] == PN_TIE &&
                      p.seq[0].length == 2, "rev2 syx: poly seq");
            Engine e;
            e.prepare(48000.0);
            e.setProgram(p);
            chord(e, true);
            Stats a = run(e, 48000);
            CHECK(!a.nan && a.peak < 4.0f && a.rms > 0.001f, "rev2 syx: plays (peak %.2f rms %.4f)", a.peak, a.rms);
        }
    }
    /* the amp envelope's RELEASE all the way up: the note still sounds a second after the key (a release cut short
       was a bug in SUPER GEMEIN - this keeps it from coming back) */
    {
        Engine e;
        e.prepare(44100.0);
        Program p;
        programInit(p);
        p.layer[0][L_ASUS] = 127;
        p.layer[0][L_AREL] = 127;
        e.setProgram(p);
        run(e, 4410);
        e.noteOn(60, 0.8f);
        run(e, 22050);
        e.noteOff(60);
        run(e, 44100);                                   /* one second after the key */
        Stats a = run(e, 4410);
        std::printf("  release max: rms %.4f a second after the key\n", a.rms);
        CHECK(a.rms > 0.001, "amp RELEASE at max: silent a second after the key (%.5f)", a.rms);
    }
    /* a patch change while keys are held: letting go ends every note (a bug SCH1T had - Phillix, Discord) */
    {
        Engine e;
        e.prepare(48000.0);
        std::vector<float> bl(256), br(256);
        auto go = [&](int n) { for (int d = 0; d < n; d += 256) e.render(bl.data(), br.data(), std::min(256, n - d)); };
        const int N = NFACTORY;
        for (int k = 0; k < N; k++) {
            e.setProgram(FACTORY[k]);
            e.noteOn(60, 0.8f); e.noteOn(64, 0.8f);
            go(4800);
            e.setProgram(FACTORY[(k + 1) % N]);
            go(2400);
            e.noteOff(60); e.noteOff(64);
            go(48000 * 12);
            CHECK(e.voicesSounding() == 0, "patch %d -> %d while keys are held: %d voices still sound", k, (k + 1) % N, e.voicesSounding());
        }
    }
    /* crackle and NaN check (as pluginval does): every parameter at random, programs and automation; a NaN fails, the
       clipped samples and the biggest jump from one sample to the next are reported (a jump = a click) */
    {
        uint32_t seed = 0x1234567u;
        auto rnd = [&seed](int lo, int hi) { seed = seed * 1664525u + 1013904223u; return lo + (int)((seed >> 8) % (uint32_t)(hi - lo + 1)); };
        long clipped = 0, total = 0;
        float worstJump = 0.0f;
        int nanAt = -1, worstAt = -1;
        std::vector<float> L(64), R(64);
        for (int it = 0; it < 160; it++) {
            Engine e;
            e.prepare(48000.0);
            Program p = FACTORY[it % NFACTORY];
            if (it >= 40) {                       /* past the factory sounds: everything at random */
                for (int l = 0; l < 2; l++)
                    for (int k = 0; k < NLAYER; k++)
                        p.layer[l][k] = (int16_t)rnd(LAYER[k].lo, LAYER[k].hi);
                for (int k = 0; k < NPROGRAM; k++)
                    p.prog[k] = (int16_t)rnd(PROGRAM[k].lo, PROGRAM[k].hi);
            }
            e.setProgram(p);
            e.host(false, 0.0, 120.0, false);
            e.noteOn(48, 0.9f); e.noteOn(55, 0.9f); e.noteOn(60, 0.9f); e.noteOn(64, 0.9f);
            float prevL = 0.0f, prevR = 0.0f;
            for (int b = 0; b < 48000 / 64; b++) {            /* a second, a knob moved every block */
                if (b > 100 && (b % 4) == 0) {
                    int k = rnd(0, NLAYER - 1);
                    e.setParam(0, k, rnd(LAYER[k].lo, LAYER[k].hi));
                }
                e.render(L.data(), R.data(), 64);
                for (int i = 0; i < 64; i++) {
                    if (!std::isfinite(L[i]) || !std::isfinite(R[i])) { if (nanAt < 0) nanAt = it; continue; }
                    total++;
                    if (std::fabs(L[i]) > 1.0f || std::fabs(R[i]) > 1.0f) clipped++;
                    float j = std::max(std::fabs(L[i] - prevL), std::fabs(R[i] - prevR));
                    if (b > 2 && j > worstJump) { worstJump = j; worstAt = it; }
                    prevL = L[i]; prevR = R[i];
                }
            }
        }
        std::printf("  fuzz: %.4f %% of samples clipped, biggest jump %.3f (run %d)\n", 100.0 * (double)clipped / (double)std::max(1L, total), worstJump, worstAt);
        CHECK(nanAt < 0, "fuzz: NaN or infinity (run %d)", nanAt);
    }
    /* clicks: a switch while a chord sounds (a wave, the effect on/off, its type, a cutoff jump). Measured as the
       hiss of the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the new sound's
       usual (its median over 30..80 ms after) - a click stands out as a burst */
    {
        struct Ev { const char *what; int p, from, to; };
        const Ev evs[] = {
            {"DIST FX", L_FX_TYPE, FX_CHORUS, FX_DISTORTION},
            {"OSC1 SHAPE", L_O1_SHAPE, 0, 2}, {"FX ON", L_FX_ON, 0, 1}, {"FX OFF", L_FX_ON, 1, 0},
                          {"FX TYPE", L_FX_TYPE, 0, 9}, {"CUTOFF jump", L_CUTOFF, 140, 70}};
        float worst = 0.0f;
        const char *worstWhat = "";
        for (const auto &ev : evs) {
            Engine e;
            e.prepare(48000.0);
            Program p = LEGACY[LEGACY_OLD + 0];
            p.layer[0][ev.p] = (int16_t)ev.from;
            if (ev.p == L_FX_TYPE) p.layer[0][L_FX_ON] = 1;
            if (ev.p == L_FX_ON || ev.p == L_FX_TYPE) p.layer[0][L_FX_MIX] = 90;
            e.setProgram(p);
            e.host(false, 0.0, 120.0, false);
            e.noteOn(48, 0.9f); e.noteOn(55, 0.9f); e.noteOn(60, 0.9f);
            std::vector<float> L(48000), R(48000), d;
            const int W = 64;
            auto hf = [&](int w) { double s = 0; for (int i = w * W + 2; i < (w + 1) * W; i++) { float a = L[i] - 2 * L[i - 1] + L[i - 2], b = R[i] - 2 * R[i - 1] + R[i - 2]; s += a * a + b * b; } return s; };
            e.render(L.data(), R.data(), 24000);                     /* half a second in: the sound before */
            std::vector<double> before;
            for (int w = 19200 / W; w < 24000 / W; w++) before.push_back(hf(w));
            std::nth_element(before.begin(), before.begin() + before.size() / 2, before.end());
            e.setParam(0, ev.p, ev.to);
            e.render(L.data(), R.data(), 4800);                      /* 100 ms after the switch */
            double burst = 0;
            for (int w = 0; w < 720 / W + 1; w++) burst = std::max(burst, hf(w));
            std::vector<double> later;
            for (int w = 1440 / W; w < 3840 / W; w++) later.push_back(hf(w));
            std::nth_element(later.begin(), later.begin() + later.size() / 2, later.end());
            double usual = std::max(later[later.size() / 2], before[before.size() / 2]) + 1e-9;   /* (the brighter of the two: a glide from one to the other is no click) */
            float ratio = (float)(burst / usual);
            std::printf("  click %-12s %.1f x\n", ev.what, ratio);
            if (ratio > worst) { worst = ratio; worstWhat = ev.what; }
        }
        std::printf("  clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat, worst);
        CHECK(worst < 20.0f, "a click: %s, %.1f x the sound's usual hiss", worstWhat, worst);
    }
    /* MPE: a note's own bend and slide (on its channel) move that note only; another channel leaves it alone; with
       MPE off a bend on any channel moves every note, as before */
    {
        auto render = [&](bool mpe, int bendCh, int slideCh) {
            Engine e;
            e.prepare(48000.0); e.setProgram(LEGACY[LEGACY_OLD + 0]); e.host(false, 0.0, 120.0, false);
            e.setMpe(mpe);
            e.noteChannel(3);
            e.noteOn(60, 0.8f);
            e.noteChannel(0);
            if (bendCh) e.mpeBend(bendCh, 0.5f);
            if (slideCh) e.mpeSlide(slideCh, 1.0f);
            std::vector<float> L(24000), R(24000);
            for (int i = 0; i < 24000; i += 256) e.render(L.data() + i, R.data() + i, std::min(256, 24000 - i));
            return L;
        };
        auto diff = [](const std::vector<float> &a, const std::vector<float> &b) {
            double d = 0;
            for (size_t i = 0; i < a.size(); i++) d += std::fabs((double)a[i] - b[i]);
            return d;
        };
        auto plain = render(true, 0, 0);
        double other = diff(plain, render(true, 2, 0)) + diff(plain, render(true, 0, 2));
        double own = diff(plain, render(true, 3, 0)), slide = diff(plain, render(true, 0, 3));
        double off = diff(render(false, 0, 0), render(false, 2, 0));
        std::printf("  MPE: own bend %.2f, own slide %.2f, other channel %.6f, MPE off %.2f\n", own, slide, other, off);
        CHECK(other < 1e-6, "MPE: bend/slide on another channel moved the note (%.6f)", other);
        CHECK(own > 1.0, "MPE: the note's own bend did nothing (%.3f)", own);
        CHECK(slide > 0.1, "MPE: the note's own slide did nothing (%.3f)", slide);
        CHECK(off > 1.0, "MPE off: a bend should move every note (%.3f)", off);
    }
    /* the hardware link: every factory program into a Rev2's bytes and back is the same program; over a Rev2's own bytes nothing REEVES does not change moves */
    {
        int bad = 0;
        for (int i = 0; i < NFACTORY; i++) {
            Program back;
            CHECK(rv::rev2FromRaw(rv::rev2ToRaw(FACTORY[i]), back), "hw: no program from the bytes");
            for (int l = 0; l < 2; l++)
                for (int q = 0; q < NLAYER; q++) {
                    if (q == L_SEQ_ON || q == L_VCM)   /* (VCM: REEVES' own, a Rev2 has no voice-card control) */
                        continue;
                    int a = FACTORY[i].layer[l][q], b = back.layer[l][q];
                    if (a != b && bad++ < 8)
                        std::printf("  hw: %s layer %d param %d: %d -> %d\n", FACTORY[i].name, l, q, a, b);
                }
        }
        CHECK(bad == 0, "hw: %d values changed on the way to the Rev2 and back", bad);
        /* over kept bytes: an unknown byte survives, a changed knob is the only byte that moves */
        std::vector<uint8_t> kept = rv::rev2ToRaw(LEGACY[LEGACY_OLD + 3]);
        kept[125] = 77;                                     /* (a byte REEVES does not read) */
        Program p;
        rv::rev2FromRaw(kept, p);
        CHECK(rv::rev2ToRaw(p, &kept) == kept, "hw: the same sound sent back changed bytes");
        p.layer[0][L_RESO] = (int16_t)(p.layer[0][L_RESO] == 10 ? 11 : 10);
        auto moved = rv::rev2ToRaw(p, &kept);
        int changed = 0;
        for (size_t k = 0; k < kept.size(); k++)
            changed += moved[k] != kept[k];
        CHECK(changed == 1 && moved[23] == (uint8_t)p.layer[0][L_RESO], "hw: one knob moved %d bytes", changed);
    }
    /* the distortion at full gain without an aliasing hash */
    {
        const float sr = 48000.0f;
        auto run = [&](int type, int p1, int p2, std::vector<float> &L) {
            rv::Fx f;
            f.prepare(sr);
            f.set(true, type, 127, (float)p1, (float)p2, false, 120, 0);
            std::vector<float> R = L;
            f.process(L.data(), R.data(), (int)L.size());
        };
        /* reverb: a click becomes a dense wash quickly (echo density at 30 ms, normalised: noise is 1), and it
         * decays (no blow-up at the longest time) */
        {
            std::vector<float> L((size_t)(sr * 3.0f), 0.0f);
            L[0] = 1.0f;
            run(FX_REVERB, 255, 127, L);
            auto dens = [&](float t) {
                size_t a = (size_t)(t * sr), w = (size_t)(0.02f * sr);
                double e = 0;
                for (size_t i = a; i < a + w; i++) e += L[i] * L[i];
                double sd = std::sqrt(e / (double)w);
                int c = 0;
                for (size_t i = a; i < a + w; i++) c += std::fabs(L[i]) > sd;
                return (double)c / (double)w / 0.3173;
            };
            double d30 = dens(0.03f), e1 = 0, e2 = 0;
            for (size_t i = (size_t)(0.2f * sr); i < (size_t)(0.4f * sr); i++) e1 += L[i] * L[i];
            for (size_t i = (size_t)(2.6f * sr); i < (size_t)(2.8f * sr); i++) e2 += L[i] * L[i];
            std::printf("  fx: reverb density at 30 ms %.2f, 0.3 -> 2.7 s %.1f dB\n", d30, 10.0 * std::log10(e2 / e1));
            CHECK(d30 > 0.6, "fx: the reverb starts grainy (%.2f)", d30);
            CHECK(e2 < e1 && std::isfinite(e2), "fx: the reverb does not decay");
        }
        /* the chorus: a ramp in, the output tells the delay; the Rev2's measured rate and depth */
        for (auto &c : {std::pair<int, int>{50, 48}, {88, 27}, {88, 127}}) {
            std::vector<float> L((size_t)(sr * 5.0f));
            for (size_t i = 0; i < L.size(); i++) L[i] = (float)i;
            run(FX_CHORUS, c.first, c.second, L);
            float lo = 1e9f, hi = -1e9f;
            std::vector<float> d(L.size());
            for (size_t i = (size_t)(0.5f * sr); i < L.size(); i++) {
                d[i] = ((float)i - L[i]) / sr * 1000.0f;
                lo = std::min(lo, d[i]), hi = std::max(hi, d[i]);
            }
            int up = 0;
            size_t first = 0, last = 0;
            for (size_t i = (size_t)(0.5f * sr) + 1; i < L.size(); i++)
                if (d[i - 1] < 9.0f && d[i] >= 9.0f && i - last > (size_t)(0.1f * sr)) {
                    if (!up++) first = i;
                    last = i;
                }
            double hz = (up - 1) * (double)sr / (double)(last - first);
            std::printf("  fx: chorus %d / %d: %.2f Hz, %.2f ms (%.2f to %.2f)\n", c.first, c.second, hz, hi - lo, lo, hi);
            CHECK(std::fabs(hz / (0.015 * c.first) - 1.0) < 0.03, "fx: chorus rate %.2f", hz);
            CHECK(std::fabs((hi - lo) / (0.14f * (float)c.second) - 1.0f) < 0.03f && lo > 0.0f, "fx: chorus depth %.2f", hi - lo);
        }
        /* distortion: no crackle on the plateaus - a slow 5 Hz sine at full gain; where the output sits on its
         * clipped top it must be smooth (the antiderivative's digits: a float version crackled at -39 dB) */
        {
            std::vector<float> L(48000);
            for (size_t i = 0; i < L.size(); i++) L[i] = 0.5f * std::sin(2.0f * (float)M_PI * 5.0f * (float)i / sr);
            run(FX_DISTORTION, 255, 127, L);
            float top = 0.0f, rough = 0.0f;
            for (size_t i = 8000; i < L.size(); i++) top = std::max(top, std::fabs(L[i]));
            for (size_t i = 8001; i + 1 < L.size(); i++)
                if (std::fabs(L[i]) > 0.9f * top)
                    rough = std::max(rough, std::fabs(L[i + 1] - 2.0f * L[i] + L[i - 1]));
            std::printf("  fx: distortion plateau roughness %.6f (top %.3f)\n", rough, top);
            CHECK(rough < 0.0005f * top, "fx: the distortion crackles on its plateaus (%.5f)", rough);
        }
        /* distortion: a 2777 Hz sine at full gain; the energy between the harmonics (Goertzel at their midpoints) */
        {
            std::vector<float> L(24000);
            for (size_t i = 0; i < L.size(); i++) L[i] = 0.5f * std::sin(2.0f * (float)M_PI * 2777.0f * (float)i / sr);
            run(FX_DISTORTION, 255, 127, L);
            auto gz = [&](double hz) {
                double w = 2.0 * M_PI * hz / sr, c = 2.0 * std::cos(w), a = 0, b = 0;
                for (size_t i = 8000; i < 24000; i++) {
                    double win = 0.5 - 0.5 * std::cos(2.0 * M_PI * (double)(i - 8000) / 16000.0);
                    double z = L[i] * win + c * a - b; b = a; a = z;
                }
                return a * a + b * b - c * a * b;
            };
            double harm = 0, mid = 0;                          /* (everything 60 Hz or more off a harmonic is hash) */
            for (double hz = 100.0; hz < 20000.0; hz += 7.0) {
                double r = std::fmod(hz, 2777.0);
                if (r < 25.0 || r > 2752.0) harm += gz(hz);
                else if (r > 60.0 && r < 2717.0) mid += gz(hz);
            }
            double db = 10.0 * std::log10(harm / std::max(mid, 1e-20));
            std::printf("  fx: distortion, harmonics over the hash between them %.1f dB\n", db);
            CHECK(db > 30.0, "fx: the distortion aliases (%.1f dB)", db);
        }
    }
    /* a sound saved by REEVES up to 2.6 (toMeasured): the same level, the same cutoff; the init patch as loud as ever */
    {
        CHECK(std::abs(FACTORY[0].layer[0][L_PGM_VOL] - LAYER[L_PGM_VOL].def) <= 1, "init patch volume %d",
              FACTORY[0].layer[0][L_PGM_VOL]);
        Program o;
        programInit(o);
        auto &A = o.layer[0];
        A[L_PGM_VOL] = 100, A[L_OSC_MIX] = 0, A[L_O1_FINE] = 10, A[L_KEYAMT] = 64, A[L_CUTOFF] = 82, A[L_FENV_AMT] = 63;
        const Program q = toMeasured(o);
        const auto &Q = q.layer[0];
        CHECK(Q[L_PGM_VOL] == 49 && Q[L_O1_FINE] == 13 && Q[L_FENV_AMT] == 48, "moved over: volume %d, fine %d, env %d", Q[L_PGM_VOL],
              Q[L_O1_FINE], Q[L_FENV_AMT]);
        const float was = 20.0f * std::exp2(82.0f * 10.0f / 164.0f), is = CUT_HZ0 * std::exp2((Q[L_CUTOFF] + 60.0f) / 12.0f);
        CHECK(std::fabs(12.0f * std::log2(is / was)) < 0.6f, "moved over: the cutoff on middle C, %.0f Hz for %.0f", is, was);
    }
    /* VCM: each voice's envelopes a shade quicker or slower (attack, decay and release; it once reached only the delay) */
    for (int amt : {0, 127}) {
        Engine e;
        e.prepare(48000.0);
        Program p = FACTORY[0];
        p.layer[0][L_VCM] = (int16_t)amt;
        p.layer[0][L_ADEC] = 80;
        p.layer[0][L_ASUS] = 0;
        e.setProgram(p);
        for (int k = 0; k < 8; k++)
            e.noteOn(48 + k, 1.0f);
        run(e, 24000);
        float lo = 1e9f, hi = 0.0f;
        for (int v = 0; v < MAXV; v++)
            if (e.voiceLevel(v) > 0.0f)
                lo = std::min(lo, e.voiceLevel(v)), hi = std::max(hi, e.voiceLevel(v));
        std::printf("  VCM %d: the voices' decays %.3f to %.3f\n", amt, lo, hi);
        CHECK(amt ? hi > 1.05f * lo : hi < 1.001f * lo, "VCM %d on the envelopes: %.3f to %.3f", amt, lo, hi);
    }
    /* the 4-pole at full resonance as on the Rev2: wide open the saw's fundamental 7 to 8.5 dB down, not more */
    /* ... and ECO's filter tuned as HIGH's near the top */
    {
        auto play = [](int reso, int cut, int q, bool saw) {
            Engine e;
            e.prepare(48000.0);
            e.setQuality(q);
            Program p = FACTORY[0];
            auto &L = p.layer[0];
            L[L_VCM] = 0, L[L_RESO] = (int16_t)reso, L[L_CUTOFF] = (int16_t)cut;
            if (!saw)
                L[L_O1_SHAPE] = L[L_O2_SHAPE] = SH_OFF, L[L_NOISE] = 2;
            e.setProgram(p);
            e.noteOn(48, 1.0f);
            run(e, 48000);
            std::vector<float> l(48000), r(48000);
            e.render(l.data(), r.data(), 48000);
            return l;
        };
        auto fund = [](const std::vector<float> &x) {
            double a = 0, b = 0;
            for (size_t i = 0; i < x.size(); i++) {
                const double w = 2.0 * 3.14159265358979 * 130.81 * (double)i / 48000.0, h = 1.0 - std::cos(2.0 * 3.14159265358979 * (double)i / (double)x.size());
                a += x[i] * h * std::cos(w), b += x[i] * h * std::sin(w);
            }
            return 10.0 * std::log10(a * a + b * b);
        };
        const double lost = fund(play(0, 164, 1, true)) - fund(play(127, 164, 1, true));
        CHECK(lost > 6.0 && lost < 9.0, "resonance 127, wide open: %.1f dB lost", lost);
        auto hz = [](const std::vector<float> &x) {
            int n = 0;
            for (size_t i = 1; i < x.size(); i++)
                n += x[i - 1] < 0.0f && x[i] >= 0.0f;
            return n;
        };
        const int h = hz(play(127, 132, 1, false)), eco = hz(play(127, 132, 0, false));
        std::printf("  resonance 127 takes %.1f dB; the whistle at 132, HIGH / ECO: %d / %d Hz\n", lost, h, eco);
        CHECK(std::abs(eco - h) < h * 3 / 100, "the whistle, HIGH %d and ECO %d Hz", h, eco);
    }
    /* the oscillators as measured on a Rev2: the pulse's width by SHAPE MOD, OSC MIX's shares */
    {
        const int at[4] = {25, 50, 75, 99};
        const float wide[4] = {0.21f, 0.455f, 0.725f, 0.975f}, pulse[4] = {0.25f, 0.50f, 0.757f, 0.995f};
        for (int i = 0; i < 4; i++) {
            Wave w;
            w.set(SH_SAW, (float)at[i] / 99.0f);
            CHECK(std::fabs(1.0f - w.spos - wide[i]) < 0.02f, "saw: the pulse at SHAPE %d is %.3f wide", at[i], 1.0f - w.spos);
            w.set(SH_TRI, (float)at[i] / 99.0f);
            CHECK(std::fabs(w.spos - wide[i]) < 0.02f, "triangle: the pulse at SHAPE %d is %.3f wide", at[i], w.spos);
            w.set(SH_PULSE, (float)at[i] / 99.0f);
            CHECK(std::fabs(w.pw - pulse[i]) < 0.02f, "pulse: SHAPE %d is %.3f wide", at[i], w.pw);
        }
        const float m = mixShare(64.0f / 127.0f);
        CHECK(mixShare(0.0f) == 0.0f && std::fabs(mixShare(1.0f) - 1.0f) < 1e-6f, "OSC MIX: its ends");
        CHECK(std::fabs(20.0f * std::log10(1.0f - m) + 7.2f) < 0.5f && std::fabs(20.0f * std::log10(m) + 5.2f) < 0.5f, "OSC MIX: its middle");
    }
    /* the BBD's echoes: left and right at the same time (a late right side combs in mono), and still wide */
    {
        Fx fx;
        fx.prepare(48000.0f);
        std::vector<float> eL(96000), eR(96000);
        uint32_t sd = 1;
        for (int i = 24000; i < 26400; i++)      /* 50 ms of noise, once the time has settled */
            eL[(size_t)i] = eR[(size_t)i] = 0.3f * rndF(sd);
        for (int i = 0; i < 96000; i += 16) {
            fx.set(true, FX_BBD, 127.0f, 128.0f, 80.0f, false, 120.0f, 0.0f);
            fx.process(&eL[(size_t)i], &eR[(size_t)i], 16);
        }
        const double late = rightLateMs(eL, eR, 48000, 26400, 60000);
        const StereoCheck c = stereoCheck(eL, eR, 48000, 0, 26400);
        std::printf("  echoes: right %.2f ms late, correlation %.2f\n", late, c.corr);
        CHECK(std::fabs(late) < 0.05 && c.corr > 0.4 && c.corr < 0.97, "the echoes: %.2f ms apart, correlation %.2f", late, c.corr);
    }
    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
