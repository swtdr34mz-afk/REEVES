/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (REEVES) */
/* A layer's EFFECT: the Rev2's thirteen types, each with MIX and two parameters (the manual's table):
 *   DELAY MONO, DDL STEREO (ping-pong), BBD DELAY (dark, saturating, a little wobble): time, feedback; synced to
 *     the clock: the note values (halved while over a second, as the Rev2 does)
 *   CHORUS, PHASER HIGH / LOW / MST (six stages; MST in stereo), FLANGER 1 (through zero, high feedback) and
 *     FLANGER 2: rate, depth
 *   REVERB: time, colour
 *   RING MOD (after Oberheim's): tuning; tracking (the lowest note sets the carrier, as a ratio)
 *   DISTORTION: gain, tone
 *   HP FILTER: cutoff, resonance
 * Everything glides (no zipper, no click), a new type crossfades in. */
#pragma once
#include "Dsp.h"
#include "Params.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace rv
{
/* The REVERB: a hall after Jon Dattorro's figure-eight tank (Effect Design 1, 1997), grown a third for a hall's size.
 * Pre-delay, four input diffusers that smear the attack into a dense wash, two cross-fed halves each with a slowly
 * moving allpass (no metallic ring, no "boing"), a damped delay and a second diffuser; the outputs taken from seven
 * points of the other half, so left and right are uncorrelated. TIME: the decay (0.3 .. 14 s), COLOUR: the damping. */
class Hall
{
public:
    void prepare(float rate)
    {
        sr = rate;
        const float k = sr / 29761.0f * SIZE;
        for (int i = 0; i < NB; i++) {
            len[i] = std::max(2, (int)std::lround(LEN[i] * k));
            buf[i].assign((size_t)(len[i] + EXC + 4), 0.0f);
        }
        pre.assign((size_t)(sr * 0.05f) + 4, 0.0f);
        clear();
    }
    void flush()
    {
        lp[0] = flushDn(lp[0]);
        lp[1] = flushDn(lp[1]);
        fbL = flushDn(fbL);
        fbR = flushDn(fbR);
        bw = flushDn(bw);
    }
    void clear()
    {
        for (auto &b : buf)
            std::fill(b.begin(), b.end(), 0.0f);
        std::fill(pre.begin(), pre.end(), 0.0f);
        std::memset(w, 0, sizeof w);
        preW = 0;
        bw = lp[0] = lp[1] = 0.0f;
        fbL = fbR = 0.0f;
    }
    /* one sample: in (mono), out yl, yr; t60 in seconds, damp in Hz */
    void run(float in, float t60, float damp, float &yl, float &yr)
    {
        const float isr = 1.0f / sr;
        /* pre-delay ~ 22 ms */
        int pn = (int)pre.size(), pd = (int)(sr * 0.022f);
        pre[(size_t)preW] = in;
        float x = pre[(size_t)((preW - pd + pn) % pn)];
        preW = (preW + 1) % pn;
        bw += (x - bw) * 0.72f;                              /* the input's bandwidth (a soft top) */
        x = bw;
        x = ap(0, x, 0.75f);
        x = ap(1, x, 0.75f);
        x = ap(2, x, 0.625f);
        x = ap(3, x, 0.625f);
        x = ap(12, x, 0.6f);                                 /* (two more, longer: a hall's denser start) */
        x = ap(13, x, 0.6f);
        /* the decay over one half's loop */
        float loop = (float)(len[4] + len[5] + len[6] + len[7]) * isr;
        float g = std::pow(10.0f, -1.5f * loop / std::max(t60, 0.1f));   /* (applied twice a half: each half of it) */
        g = g > 0.985f ? 0.985f : g;
        float kd = 1.0f - std::exp(-2.0f * PI * damp * isr);
        mph += 0.62f * isr;
        if (mph >= 1.0f)
            mph -= 1.0f;
        const float ex = (float)EXC * 0.5f;
        /* left half (fed by the right's end), right half (fed by the left's) */
        float a = x + fbR * g;
        a = apMod(4, a, -0.7f, ex * (1.0f + std::sin(2.0f * PI * mph)));
        a = dly(5, a);
        lp[0] += (a - lp[0]) * kd;
        a = ap(6, lp[0] * g, 0.5f);
        float l2 = dly(7, a);
        float b = x + fbL * g;
        b = apMod(8, b, -0.7f, ex * (1.0f + std::cos(2.0f * PI * mph)));
        b = dly(9, b);
        lp[1] += (b - lp[1]) * kd;
        b = ap(10, lp[1] * g, 0.5f);
        float r2 = dly(11, b);
        fbL = l2;
        fbR = r2;
        /* the taps (Dattorro's table, scaled) */
        /* the diffused input itself as the hall's early part, the right through one more diffuser (no hole in the
           first tenth of a second) */
        float eR = ap(14, x, 0.6f);
        yl = 0.3f * x + 0.6f * (tap(9, 266) + tap(9, 2974) - tap(10, 1913) + tap(11, 1996) - tap(5, 1990) - tap(6, 187) - tap(7, 1066));
        yr = 0.3f * eR + 0.6f * (tap(5, 353) + tap(5, 3627) - tap(6, 1228) + tap(7, 2673) - tap(9, 2111) - tap(10, 335) - tap(11, 121));
    }

private:
    static constexpr int NB = 15, EXC = 32;
    static constexpr float SIZE = 1.35f;
    /* 0-3 input diffusers, 4 moving allpass L, 5 delay L, 6 allpass L, 7 delay L, 8-11 the same for the right, 12-13 two more
     input diffusers, 14 the right's early diffuser */
    static constexpr float LEN[NB] = {142, 107, 379, 277, 672, 4453, 1800, 3720, 908, 4217, 2656, 3163, 557, 853, 1201};
    std::vector<float> buf[NB], pre;
    int len[NB] = {}, w[NB] = {}, preW = 0;
    float sr = 44100.0f, bw = 0.0f, lp[2] = {}, fbL = 0.0f, fbR = 0.0f, mph = 0.0f;

    float &at(int i, int back)
    {
        int n = (int)buf[i].size();
        int p = w[i] - back;
        while (p < 0)
            p += n;
        return buf[i][(size_t)p];
    }
    void push(int i, float v)
    {
        buf[i][(size_t)w[i]] = v;
        w[i] = (w[i] + 1) % (int)buf[i].size();
    }
    float dly(int i, float v)
    {
        float y = at(i, len[i]);
        push(i, v);
        return y;
    }
    float ap(int i, float v, float k)
    {
        float z = at(i, len[i]);
        float u = v + k * z;
        push(i, u);
        return z - k * u;
    }
    float apMod(int i, float v, float k, float exc)
    {
        float d = (float)len[i] + exc;
        int i0 = (int)d;
        float f = d - (float)i0, z = at(i, i0) * (1.0f - f) + at(i, i0 + 1) * f;
        float u = v + k * z;
        push(i, u);
        return z - k * u;
    }
    float tap(int i, float n) { return at(i, std::max(1, (int)std::lround(n * sr / 29761.0f * SIZE))); }
};

class Fx
{
public:
    void prepare(float sampleRate)
    {
        sr = sampleRate;
        dlN = 1;
        while (dlN < (int)(sr * 1.55f) + 8)
            dlN <<= 1;
        dl[0].assign((size_t)dlN, 0.0f);
        dl[1].assign((size_t)dlN, 0.0f);
        mdN = 1;
        while (mdN < (int)(sr * 0.04f))
            mdN <<= 1;
        md[0].assign((size_t)mdN, 0.0f);
        md[1].assign((size_t)mdN, 0.0f);
        hall.prepare(sr);
        clear();
    }
    void clear()
    {
        /* the delay lines: no loop over them (MBs at high rates, mid-audio) - what was there is just not read */
        dlFill = mdFill = 0;
        hall.clear();
        std::memset(ph6, 0, sizeof ph6);
        std::memset(bbdLp, 0, sizeof bbdLp);
        std::memset(fbS, 0, sizeof fbS);
        dlW = mdW = 0;
        hpS1[0] = hpS1[1] = hpS2[0] = hpS2[1] = 0.0f;
        dsLp[0] = dsLp[1] = 0.0f;
        std::memset(bbdLp2, 0, sizeof bbdLp2);
        std::memset(bbdEnv, 0, sizeof bbdEnv);
        std::memset(chLp, 0, sizeof chLp);
        std::memset(chEnv, 0, sizeof chEnv);
        std::memset(dsX1, 0, sizeof dsX1);
        std::memset(dsF1, 0, sizeof dsF1);
        std::memset(dsPre, 0, sizeof dsPre);
        std::memset(dsPost, 0, sizeof dsPost);
        std::memset(dsDc, 0, sizeof dsDc);
        std::memset(dsDcX, 0, sizeof dsDcX);
        std::memset(osZ, 0, sizeof osZ);
        std::memset(osU, 0, sizeof osU);
        tail = 0.0f;
    }
    /* the parameters (each block): on, type, mix 0..127, p1 0..255, p2 0..127, synced (delays), the tempo, the
     * lowest note's pitch (Hz: RING MOD's tracking; 0 none) */
    void set(bool on_, int type_, float mix_, float p1_, float p2_, bool synced_, float bpm_, float trackHz_)
    {
        wantOn = on_;
        wantType = type_;
        tMix = clampf(mix_, 0.0f, 127.0f) / 127.0f;
        tP1 = clampf(p1_, 0.0f, 255.0f);
        tP2 = clampf(p2_, 0.0f, 127.0f);
        synced = synced_;
        bpm = bpm_ < 20.0f ? 120.0f : bpm_;
        trackHz = trackHz_;
        if (!init) {
            type = wantType;
            on = wantOn;
            sMix = tMix;
            sP1 = tP1;
            sP2 = tP2;
            xf = on ? 1.0f : 0.0f;
            init = true;
        }
    }
    float tailLevel() const { return tail; }

    int prime = -1;                                                 /* switched on: samples still filling (-1: none) */
    void process(float *L, float *R, int n)
    {
        const float kp = 1.0f - std::exp(-1.0f / (0.02f * sr));     /* the parameters' glide: 20 ms */
        const float kx = 1.0f / (0.012f * sr);                      /* a crossfade: 12 ms */
        for (int i = 0; i < n; i++) {
            /* a new type or off: out, then the new one in */
            bool wantRun = wantOn;
            if (wantType != type && xf <= 0.0f) {                   /* silent (off, or faded out): take the new type now */
                type = wantType;
                clearState();
            }
            if ((wantType != type || !wantRun) && xf > 0.0f) {
                xf -= kx;
                if (xf <= 0.0f) {
                    xf = 0.0f;
                    if (wantType != type) {
                        type = wantType;
                        clearState();
                    }
                }
            } else if (wantType == type && wantRun && xf < 1.0f) {
                if (xf == 0.0f && prime < 0) {               /* switched on: emptied, then 30 ms filled before it is heard */
                    clearState();
                    prime = (int)(0.03f * sr);
                }
                if (prime > 0) {                             /* (its delay lines filling: no step from silence to sound) */
                    float pl = L[i], pr = R[i], wl0 = pl, wr0 = pr;
                    run(pl, pr, wl0, wr0);
                    prime--;
                } else {
                    prime = -1;
                    xf = minf(1.0f, xf + kx);
                }
            }
            if (!wantRun && xf == 0.0f)
                prime = -1;
            on = xf > 0.0f;
            sMix += (tMix - sMix) * kp;
            sP1 += (tP1 - sP1) * kp;
            sP2 += (tP2 - sP2) * kp;
            float x0 = L[i], x1 = R[i];
            if (!on) {                       /* off: the dry as it is */
                tail *= 0.9999f;
                continue;
            }
            float wl = x0, wr = x1;
            run(x0, x1, wl, wr);
            float m = sMix * xf, s = 1.0f - m;
            L[i] = x0 * s + wl * m;
            R[i] = x1 * s + wr * m;
            float a = std::fabs(wl) + std::fabs(wr);
            tail = a > tail ? a : tail * 0.99995f;
        }
        for (int c = 0; c < 2; c++) {
            bbdLp[c] = flushDn(bbdLp[c]);
            hpS1[c] = flushDn(hpS1[c]);
            hpS2[c] = flushDn(hpS2[c]);
            for (int k = 0; k < 6; k++)
                ph6[c][k] = flushDn(ph6[c][k]);
        }
        hall.flush();
    }

private:
    static constexpr float DLY_BEATS[11] = {4.0f, 3.0f, 2.0f, 1.5f, 1.0f, 2.0f / 3.0f, 0.75f, 0.5f, 1.0f / 3.0f, 0.375f, 0.25f};

    float sr = 44100.0f;
    bool init = false, wantOn = false, on = false, synced = false;
    int wantType = FX_DDL_STEREO, type = FX_DDL_STEREO;
    float tMix = 0, tP1 = 0, tP2 = 0, sMix = 0, sP1 = 0, sP2 = 0, xf = 0, bpm = 120, trackHz = 0, tail = 0;
    float dlTime[2] = {0.25f, 0.25f};     /* the delay's time, gliding (seconds) */

    std::vector<float> dl[2], md[2];
    Hall hall;
    int dlN = 1, dlW = 0, mdN = 1, mdW = 0, dlFill = 0, mdFill = 0;   /* fill: samples written since the last clear */
    float lfoPh = 0.0f, ph6[2][6] = {}, fbS[2] = {}, bbdLp[2] = {}, bbdWob = 0.0f;
    float hpS1[2] = {}, hpS2[2] = {}, dsLp[2] = {}, ringPh = 0.0f;
    float bbdLp2[2] = {}, bbdDrift = 0.0f, bbdDriftT = 0.0f, bbdEnv[2] = {};   /* the BBD's second pole, its clock's drift, the compander */
    float chLp[2][2] = {}, chEnv[2] = {};                                      /* the chorus' and flangers' BBD: two poles, the compander */
    float dsX1[2] = {}, dsF1[2] = {}, dsPre[2] = {}, dsPost[2] = {}, dsDc[2] = {}, dsDcX[2] = {};   /* the distortion's ADAA and filters */
    float ringDrift = 0.0f;
    float osU[2][4][2] = {}, osZ[2][4][2] = {}, osC[4][5] = {}, osFor = 0.0f;   /* the distortion's 4x oversampling: its decimation filter */
    uint32_t seed = 0x13579BDFu;

    void clearState()
    {
        float keep = tail;
        clear();
        tail = keep;
    }
    inline float rd(const std::vector<float> &b, int N, int w, float d) const   /* d samples back, interpolated */
    {
        const int fill = (&b == &dl[0] || &b == &dl[1]) ? dlFill : mdFill;
        if (d + 1.0f > (float)fill)
            return 0.0f;                                         /* (older than the last clear: silence) */
        float p = (float)w - d;
        while (p < 0.0f)
            p += (float)N;
        int i0 = (int)p;
        float f = p - (float)i0;
        float a = b[(size_t)(i0 & (N - 1))], c = b[(size_t)((i0 + 1) & (N - 1))];
        return a + (c - a) * f;
    }
    float delaySeconds()
    {
        if (synced) {
            int k = (int)(sP1 * 11.0f / 256.0f);
            float t = DLY_BEATS[k < 0 ? 0 : k > 10 ? 10 : k] * 60.0f / bpm;
            while (t > maxTime())
                t *= 0.5f;
            return t;
        }
        /* the Rev2's times, measured: straight lines over TIME (0..255) */
        float x = sP1 / 255.0f;
        if (type == FX_DDL_STEREO)
            return 0.00287f + 0.72453f * x;
        if (type == FX_BBD)
            return 0.1876f + 1.3003f * x;
        return 0.00287f + 1.45013f * x;
    }
    float maxTime() const { return type == FX_DDL_STEREO ? 0.7274f : type == FX_BBD ? 1.4879f : 1.453f; }

    void run(float x0, float x1, float &yl, float &yr)
    {
        const float isr = 1.0f / sr;
        switch (type) {
        case FX_DELAY_MONO:
        case FX_DDL_STEREO:
        case FX_BBD: {
            float t = delaySeconds();
            float kt = type == FX_BBD ? 0.00012f : 0.00035f;       /* the time glides (a tape's bend, no click) */
            kt = 1.0f - std::pow(1.0f - kt, 44100.0f * isr);
            dlTime[0] += (t - dlTime[0]) * kt;
            float fb = minf(sP2 / 127.0f * 1.02f, 0.98f);
            float d = dlTime[0] * sr;
            if (type == FX_BBD) {                                  /* a wobble, as a BBD's clock drifts */
                bbdWob += 2.0f * PI * 0.6f * isr;
                if (bbdWob > 2.0f * PI)
                    bbdWob -= 2.0f * PI;
                d *= 1.0f + 0.0025f * std::sin(bbdWob);
            }
            d = clampf(d, 2.0f, (float)dlN - 4.0f);
            /* the echoes' tone, measured: a low-pass at about 7.5 kHz (mono), 5.6 kHz (DDL), 5.9 kHz (BBD) */
            const float eck = 1.0f - std::exp(-2.0f * PI * (type == FX_DELAY_MONO ? 7500.0f : type == FX_DDL_STEREO ? 5600.0f : 5900.0f) * isr);
            if (type == FX_DELAY_MONO) {
                float in = 0.5f * (x0 + x1), y = rd(dl[0], dlN, dlW, d);
                bbdLp[0] += (y - bbdLp[0]) * eck;
                y = bbdLp[0];
                dl[0][(size_t)dlW] = in + softT(y * fb);
                yl = yr = y;
            } else if (type == FX_DDL_STEREO) {                     /* ping-pong */
                float a = rd(dl[0], dlN, dlW, d), b = rd(dl[1], dlN, dlW, d);
                bbdLp[0] += (a - bbdLp[0]) * eck;
                bbdLp[1] += (b - bbdLp[1]) * eck;
                a = bbdLp[0];
                b = bbdLp[1];
                dl[0][(size_t)dlW] = 0.5f * (x0 + x1) + b * fb;
                dl[1][(size_t)dlW] = a * fb;
                yl = a;
                yr = b;
            } else {
                /* BBD, as the chips behave: a fixed number of buckets, so a longer time is a slower clock and a
                 * narrower band - the echoes darker the longer the time (the measured 5.9 kHz at the shortest, about
                 * 1.6 kHz at the longest), through two poles as the reconstruction filters; each pass a little
                 * softer and rounder (saturating), the compander's faint hiss that rises with the signal, the clock
                 * wandering slowly as well as its 0.6 Hz wobble */
                float fcB = clampf(9200.0f * std::pow(0.1876f / std::max(0.1876f, dlTime[0]), 0.62f), 2400.0f, 9600.0f);   /* (per pole: the pair -3 dB at 5.9 kHz down to about 1.6 kHz) */
                float k = 1.0f - std::exp(-2.0f * PI * fcB * isr);
                bbdDriftT += isr;
                if (bbdDriftT > 0.35f) {
                    bbdDriftT = 0.0f;
                    bbdDrift = 0.7f * bbdDrift + 0.3f * rndF(seed);
                }
                float dd = d * (1.0f + 0.0012f * bbdDrift);
                for (int c = 0; c < 2; c++) {
                    float y = rd(dl[c], dlN, dlW, dd * (c ? 1.012f : 1.0f));
                    bbdLp[c] += (y - bbdLp[c]) * k;
                    bbdLp2[c] += (bbdLp[c] - bbdLp2[c]) * k;
                    float o = bbdLp2[c];
                    float in = c ? x1 : x0;
                    bbdEnv[c] += (std::fabs(o) - bbdEnv[c]) * 0.0005f;
                    float hiss = (0.00035f + 0.004f * bbdEnv[c]) * rndF(seed);   /* (about -70 dB, breathing with the echo) */
                    dl[c][(size_t)dlW] = softT((in + o * fb) * 0.9f) * 1.05f + hiss;
                    (c ? yr : yl) = o;
                }
            }
            dlW = (dlW + 1) & (dlN - 1);
            if (dlFill < dlN)
                dlFill++;
            break;
        }
        case FX_CHORUS:
        case FX_FLANGER1:
        case FX_FLANGER2: {
            float rate;
            if (type == FX_CHORUS) {                                /* (measured: 0.045 / 0.52 / 1.84 / 3.16 / 3.66 Hz at
                                                                       0 / 25 / 50 / 75 / 100 %) */
                static const float HZ[5] = {0.045f, 0.52f, 1.84f, 3.16f, 3.66f};
                float x = clampf(sP1 / 255.0f, 0.0f, 1.0f) * 4.0f;
                int i = x >= 3.0f ? 3 : (int)x;
                rate = HZ[i] * std::pow(HZ[i + 1] / HZ[i], x - (float)i);
            } else
                rate = 0.02f + std::pow(sP1 / 255.0f, 2.0f) * 6.0f;
            float depth = sP2 / 127.0f;
            lfoPh += rate * isr;
            if (lfoPh >= 1.0f)
                lfoPh -= 1.0f;
            float ml = 0.5f + 0.5f * std::sin(2.0f * PI * lfoPh), mr = 0.5f + 0.5f * std::sin(2.0f * PI * (lfoPh + 0.25f));
            md[0][(size_t)mdW] = x0 + (type != FX_CHORUS ? fbS[0] : 0.0f);
            md[1][(size_t)mdW] = x1 + (type != FX_CHORUS ? fbS[1] : 0.0f);
            /* the vintage ones are bucket brigades: the wet through two poles (the chorus -3 dB about 7 kHz, the
             * flangers' short delays a faster clock: about 9.5 kHz), a touch of saturation and the compander's faint hiss */
            const float kc = 1.0f - std::exp(-2.0f * PI * (type == FX_CHORUS ? 11000.0f : 15000.0f) * isr);
            auto bbd = [&](int c, float v) {
                chLp[c][0] += (v - chLp[c][0]) * kc;
                chLp[c][1] += (chLp[c][0] - chLp[c][1]) * kc;
                chEnv[c] += (std::fabs(chLp[c][1]) - chEnv[c]) * 0.0005f;
                return softT(chLp[c][1] * 0.85f) * (1.0f / 0.85f) + (0.0002f + 0.002f * chEnv[c]) * rndF(seed);
            };
            if (type == FX_CHORUS) {
                /* the Rev2's chorus, measured: a triangle, left and right 180 degrees apart, the depth a straight line
                 * (8.8 ms peak to peak at full); the base delay (8 ms) not measured */
                float tri = lfoPh < 0.5f ? 2.0f * lfoPh : 2.0f - 2.0f * lfoPh;
                float base = 0.008f * sr, sw = 0.0088f * depth * sr;
                yl = bbd(0, rd(md[0], mdN, mdW, base + sw * (tri - 0.5f)));
                yr = bbd(1, rd(md[1], mdN, mdW, base + sw * (0.5f - tri)));
            } else {
                /* FLANGER 1: high feedback; FLANGER 2: none (the manual's). The delay sweeps exponentially (the comb
                 * moves evenly by ear), 0.25 ms to about 8 ms at full depth; the wet is the flanger's own mix of the
                 * dry and the delay - the notches are in it, so MIX at full (as the manual advises) is the classic sound */
                bool f1 = type == FX_FLANGER1;
                float fb = f1 ? 0.82f : 0.0f;
                float lo = 0.00025f * sr, hi = (0.0006f + 0.0074f * depth) * sr;
                float a = bbd(0, rd(md[0], mdN, mdW, lo * std::pow(hi / lo, ml)));
                float b = bbd(1, rd(md[1], mdN, mdW, lo * std::pow(hi / lo, mr)));
                fbS[0] = softT(a * fb);
                fbS[1] = softT(b * fb);
                float g = f1 ? 0.42f : 0.5f;                     /* (with feedback the peaks ring higher: a little lower) */
                yl = g * (x0 + a);
                yr = g * (x1 + b);
            }
            mdW = (mdW + 1) & (mdN - 1);
            if (mdFill < mdN)
                mdFill++;
            break;
        }
        case FX_PHASER_HI:
        case FX_PHASER_LO:
        case FX_PHASER_MST: {
            float rate = 0.03f + std::pow(sP1 / 255.0f, 2.0f) * 7.0f, depth = sP2 / 127.0f;
            float fb = type == FX_PHASER_HI ? 0.78f : type == FX_PHASER_LO ? 0.35f : 0.12f;   /* (MST: Oberheim's PS-1 had no regeneration knob - its smooth swirl) */
            lfoPh += rate * isr;
            if (lfoPh >= 1.0f)
                lfoPh -= 1.0f;
            for (int c = 0; c < 2; c++) {
                float ph = lfoPh + (type == FX_PHASER_MST && c ? 0.25f : 0.0f);
                float m = 0.5f + 0.5f * std::sin(2.0f * PI * ph);
                float fc = 180.0f * std::exp2(depth * 4.5f * m + (1.0f - depth) * 2.0f);
                float t = tanW(clampf(PI * fc * isr, 0.0f, 1.2f)), a = (t - 1.0f) / (t + 1.0f);
                float x = (c ? x1 : x0) + fbS[c] * fb;
                for (int k = 0; k < 6; k++) {                    /* first-order allpasses */
                    float y = a * x + ph6[c][k];
                    ph6[c][k] = x - a * y;
                    x = y;
                }
                fbS[c] = softT(x);
                (c ? yr : yl) = x;
            }
            /* (wet alone is the phaser's sweep against nothing: the notches come with the dry, so half and half) */
            yl = 0.5f * (yl + x0);
            yr = 0.5f * (yr + x1);
            break;
        }
        case FX_REVERB: {
            float t60 = 0.3f + std::pow(sP1 / 255.0f, 1.6f) * 14.0f;
            float damp = 1500.0f * std::exp2(sP2 / 127.0f * 3.6f);
            hall.run(0.5f * (x0 + x1), t60, damp, yl, yr);
            break;
        }
        case FX_RINGMOD: {
            float f;
            if (sP2 >= 64.0f && trackHz > 0.0f)                  /* tracking: a ratio to the lowest note */
                f = trackHz * std::exp2((sP1 - 128.0f) / 32.0f);
            else
                f = 20.0f * std::exp2(sP1 / 255.0f * 8.0f);
            ringDrift += (0.6f * rndF(seed) - ringDrift) * 0.00002f;   /* (the carrier oscillator drifting a hair) */
            ringPh += f * (1.0f + 0.004f * ringDrift) * isr;
            if (ringPh >= 1.0f)
                ringPh -= ringPh >= 2.0f ? 2.0f : 1.0f;
            float c = std::sin(2.0f * PI * ringPh);
            /* an analog multiplier (Oberheim's used a four-quadrant chip): its inputs round off when hit hard, and the
             * nulls are never perfect - a faint carrier and a faint dry bleed through (about -40 dB) */
            yl = softT(x0 * 0.8f) * 1.25f * softT(c * 1.1f) * 1.1f + 0.008f * c + 0.01f * x0;
            yr = softT(x1 * 0.8f) * 1.25f * softT(c * 1.1f) * 1.1f + 0.008f * c + 0.01f * x1;
            break;
        }
        case FX_DISTORTION: {
            /* "digital, with an analog character" - voiced like a good analog drive: the highs lifted before the
             * clipper and taken down after it (the fizz kept out, the bite kept), the lows below about 120 Hz clipped
             * less (the bass stays round), an asymmetric tube-like curve (even harmonics) computed with its
             * antiderivative (ADAA) at four times the rate (no aliasing hash even at full gain), the DC it makes removed, then TONE */
            float g = 1.0f + std::pow(sP1 / 255.0f, 1.5f) * 60.0f;
            float fc = 800.0f * std::exp2(sP2 / 127.0f * 4.3f);
            float k = 1.0f - std::exp(-2.0f * PI * fc * isr);
            float lvl = 1.0f / (1.0f + 0.35f * std::sqrt(g));
            const float kPre = 1.0f - std::exp(-2.0f * PI * 1200.0f * isr), kLow = 1.0f - std::exp(-2.0f * PI * 120.0f * isr);
            const float kDc = 1.0f - std::exp(-2.0f * PI * 12.0f * isr), bias = 0.22f, tb = std::tanh(bias);
            if (osFor != sr) {                                       /* (the decimation filter, made once per rate) */
                osFor = sr;
                const float Qs[4] = {0.5098f, 0.6013f, 0.9000f, 2.5629f};
                float w = 2.0f * PI * std::min(19000.0f, 0.42f * sr) / (4.0f * sr), cw = std::cos(w), sw = std::sin(w);
                for (int b = 0; b < 4; b++) {
                    float al = sw / (2.0f * Qs[b]), a0 = 1.0f + al;
                    osC[b][0] = (1.0f - cw) * 0.5f / a0; osC[b][1] = (1.0f - cw) / a0; osC[b][2] = osC[b][0];
                    osC[b][3] = -2.0f * cw / a0; osC[b][4] = (1.0f - al) / a0;
                }
            }
            auto lc = [](float v) { float a = std::fabs(v); return a + std::log1p(std::exp(-2.0f * a)) - 0.69314718f; };   /* log cosh */
            auto F = [&](float v) { return lc(v + bias) - v * tb; };                                                    /* its antiderivative */
            for (int c = 0; c < 2; c++) {
                float x = c ? x1 : x0;
                dsPre[c] += (x - dsPre[c]) * kPre;                   /* (below 1.2 kHz) */
                dsLp[c] += (x - dsLp[c]) * kLow;                     /* (below 120 Hz) */
                float hiPart = x - dsPre[c], low = dsLp[c];
                float vIn = (x - low * 0.55f + hiPart * 0.6f) * g;   /* (the lows less driven, the highs lifted) */
                float y = 0.0f;
                for (int j = 1; j <= 4; j++) {                       /* (four times the rate: the clipper's overtones
                                                                        filtered off before they can fold back) */
                    float v = j == 1 ? 4.0f * vIn : 0.0f, u;         /* (up: the sample and three zeros, through the same
                                                                        filter: no images of the input to distort) */
                    for (int b = 0; b < 4; b++) {
                        const float *q = osC[b];
                        float o = q[0] * v + osU[c][b][0];
                        osU[c][b][0] = q[1] * v - q[3] * o + osU[c][b][1];
                        osU[c][b][1] = q[2] * v - q[4] * o;
                        v = o;
                    }
                    float dx = v - dsX1[c];
                    if (std::fabs(dx) > 1e-4f)
                        u = (F(v) - F(dsX1[c])) / dx;
                    else
                        u = std::tanh(0.5f * (v + dsX1[c]) + bias) - tb;
                    dsX1[c] = v;
                    for (int b = 0; b < 4; b++) {                    /* (8th-order Butterworth at 19 kHz, transposed DF II) */
                        const float *q = osC[b];
                        float o = q[0] * u + osZ[c][b][0];
                        osZ[c][b][0] = q[1] * u - q[3] * o + osZ[c][b][1];
                        osZ[c][b][1] = q[2] * u - q[4] * o;
                        u = o;
                    }
                    y = u;
                }
                y += low * 0.55f * 0.9f;                              /* (the lows' clean share back) */
                dsDc[c] += (y - dsDc[c]) * kDc;
                y -= dsDc[c];
                dsPost[c] += (y - dsPost[c]) * k;                    /* TONE */
                (c ? yr : yl) = dsPost[c] * lvl * 1.4f;
            }
            break;
        }
        case FX_HPF: {
            float fc = 20.0f * std::exp2(sP1 / 255.0f * 9.3f);
            float q = 0.5f + sP2 / 127.0f * 9.0f;
            float g = tanW(clampf(PI * fc * isr, 0.0f, 1.2f)), k = 1.0f / q;
            float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1;
            for (int c = 0; c < 2; c++) {
                float x = c ? x1 : x0;
                float v3 = x - hpS2[c], v1 = a1 * hpS1[c] + a2 * v3, v2 = hpS2[c] + g * v1;
                hpS1[c] = 2.0f * v1 - hpS1[c];
                hpS2[c] = 2.0f * v2 - hpS2[c];
                (c ? yr : yl) = softT((x - k * v1 - v2) * 0.8f) * 1.25f;
            }
            break;
        }
        default: yl = x0; yr = x1;
        }
    }
};
} // namespace rv
