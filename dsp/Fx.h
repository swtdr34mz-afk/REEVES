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
#include "../common/swtd_delay.h"

namespace rv
{
/* The REVERB: a hall from a diffuser and a feedback delay network (the way the smooth modern algorithmic halls are
 * built), in place of the figure-eight plate whose grainy start and metallic ring made it sound cheap.
 *   - pre-delay 18 ms
 *   - DIFFUSER: the input spread over 8 channels, through 4 steps of short delays (each channel its own length, each
 *     step about 1.5 times longer), each step mixed by an 8 x 8 Hadamard matrix with polarities flipped: a single
 *     click is a dense wash within 30 ms - no grains, no flutter
 *   - TANK: 8 long delays (59 to 151 ms, no common factors) fed back through a Householder matrix (every line into
 *     every other, energy kept), each line its own gain for the decay (TIME: -60 dB after 0.3 .. 14 s), damped
 *     (COLOUR: the highs dying faster, as in a real room), a low cut so nothing rumbles up, and its length wandering
 *     slowly and a little (each its own rate): no fixed modes, so no ring, no metal
 *   - out: the diffused start (the early part) and the tank, left and right from different lines (wide, uncorrelated) */
class Hall
{
public:
    void prepare(float rate)
    {
        sr = rate;
        uint32_t r = 0x2468ACE1u;
        auto rnd = [&r]() { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (float)(r >> 8) / 16777216.0f; };
        for (int s = 0; s < NS; s++)
            for (int c = 0; c < 8; c++) {
                float ms = DIFF_MS[s] * ((float)c + 0.15f + 0.7f * rnd()) / 8.0f;
                dLen[s][c] = std::max(2, (int)std::lround(ms * 0.001f * sr));
                dBuf[s][c].assign((size_t)dLen[s][c] + 1, 0.0f);
                flip[s][c] = rnd() < 0.5f ? -1.0f : 1.0f;
            }
        for (int c = 0; c < 8; c++) {
            tLen[c] = TANK_MS[c] * 0.001f * sr;
            int n = 1;
            while (n < (int)(tLen[c] + MOD_MS * 0.001f * sr) + 8)
                n <<= 1;
            tBuf[c].assign((size_t)n, 0.0f);
            modRate[c] = 0.09f + 0.06f * (float)c + 0.05f * rnd();
            modPh[c] = rnd();
        }
        pre.assign((size_t)(sr * 0.03f) + 4, 0.0f);
        clear();
    }
    void flush()
    {
        for (int c = 0; c < 8; c++) {
            lpS[c] = flushDn(lpS[c]);
            hpS[c] = flushDn(hpS[c]);
        }
        bw = flushDn(bw);
    }
    void clear()
    {
        for (auto &st : dBuf)
            for (auto &b : st)
                std::fill(b.begin(), b.end(), 0.0f);
        for (auto &b : tBuf)
            std::fill(b.begin(), b.end(), 0.0f);
        std::fill(pre.begin(), pre.end(), 0.0f);
        std::memset(dW, 0, sizeof dW);
        std::memset(tW, 0, sizeof tW);
        std::memset(lpS, 0, sizeof lpS);
        std::memset(hpS, 0, sizeof hpS);
        preW = 0;
        bw = 0.0f;
    }
    /* one sample: in (mono), out yl, yr; t60 in seconds, damp in Hz */
    void run(float in, float t60, float damp, float &yl, float &yr)
    {
        const float isr = 1.0f / sr;
        int pn = (int)pre.size(), pd = (int)(sr * 0.018f);
        pre[(size_t)preW] = in;
        float x = pre[(size_t)((preW - pd + pn) % pn)];
        preW = (preW + 1) % pn;
        bw += (x - bw) * (1.0f - std::exp(-2.0f * PI * 9000.0f * isr));   /* (the input's top softened) */
        /* the diffuser */
        float v[8];
        for (int c = 0; c < 8; c++)
            v[c] = (c & 1) ? -bw : bw;
        for (int s = 0; s < NS; s++) {
            for (int c = 0; c < 8; c++) {
                auto &b = dBuf[s][c];
                int n = (int)b.size(), w = dW[s][c];
                float o = b[(size_t)((w + 1) % n)];   /* (the oldest: dLen back) */
                b[(size_t)w] = v[c];
                dW[s][c] = (w + 1) % n;
                v[c] = o * flip[s][c];
            }
            hadamard(v);
        }
        /* the tank */
        if (t60 != lastT60 || damp != lastDamp) {
            lastT60 = t60;
            lastDamp = damp;
            for (int c = 0; c < 8; c++)
                gain[c] = std::pow(10.0f, -3.0f * (tLen[c] * isr) / std::max(t60 * 1.35f, 0.1f));   /* (1.35: the damping takes its share of the decay - as long as the old hall by ear) */
            kLp = 1.0f - std::exp(-2.0f * PI * damp * isr);
        }
        const float kHp = 1.0f - std::exp(-2.0f * PI * 40.0f * isr), depth = MOD_MS * 0.0005f * sr;
        float t[8];
        for (int c = 0; c < 8; c++) {
            modPh[c] += modRate[c] * isr;
            if (modPh[c] >= 1.0f)
                modPh[c] -= 1.0f;
            float d = tLen[c] + depth * (1.0f + std::sin(2.0f * PI * modPh[c]));
            auto &b = tBuf[c];
            int mask = (int)b.size() - 1;
            float p = (float)tW[c] - d;
            int i0 = (int)std::floor(p);
            float f = p - (float)i0;
            float a0 = b[(size_t)(i0 & mask)], a1 = b[(size_t)((i0 + 1) & mask)];
            float o = a0 + (a1 - a0) * f;
            lpS[c] += (o - lpS[c]) * kLp;                   /* COLOUR: the highs die faster */
            hpS[c] += (lpS[c] - hpS[c]) * kHp;               /* (and nothing rumbles up) */
            t[c] = (lpS[c] - hpS[c]) * gain[c];
        }
        float out[8];
        std::memcpy(out, t, sizeof out);
        hadamard(t);                                     /* (the full mix: every line into every other, evenly) */
        for (int c = 0; c < 8; c++) {
            tBuf[c][(size_t)tW[c]] = t[c] + v[c] * 0.6f;
            tW[c] = (tW[c] + 1) & ((int)tBuf[c].size() - 1);
        }
        /* out: a little of the diffused start, the tank's lines split between left and right */
        float l = out[0] - out[2] + out[4] - out[6] + 0.5f * (out[1] + out[5]);
        float r = out[1] - out[3] + out[5] - out[7] + 0.5f * (out[2] + out[6]);
        float el = v[0] + v[3], er = v[1] + v[2];
        yl = 1.1f * l + 0.44f * el;                        /* (as loud as the old hall: patches keep their balance) */
        yr = 1.1f * r + 0.44f * er;
    }

private:
    static constexpr int NS = 4;
    static constexpr float DIFF_MS[NS] = {7.0f, 11.0f, 17.0f, 26.0f};
    static constexpr float TANK_MS[8] = {59.3f, 67.9f, 79.1f, 88.7f, 101.3f, 113.9f, 131.7f, 151.1f};
    static constexpr float MOD_MS = 0.6f;                  /* (each line's length wandering by up to 0.6 ms) */
    std::vector<float> dBuf[NS][8], tBuf[8], pre;
    int dLen[NS][8] = {}, dW[NS][8] = {}, tW[8] = {}, preW = 0;
    float flip[NS][8] = {}, tLen[8] = {}, modRate[8] = {}, modPh[8] = {}, lpS[8] = {}, hpS[8] = {}, gain[8] = {};
    float sr = 44100.0f, bw = 0.0f, kLp = 1.0f, lastT60 = -1.0f, lastDamp = -1.0f;

    static void hadamard(float *v)
    {
        for (int h = 1; h < 8; h <<= 1)
            for (int i = 0; i < 8; i += h * 2)
                for (int j = i; j < i + h; j++) {
                    float a = v[j], b = v[j + h];
                    v[j] = a + b;
                    v[j + h] = a - b;
                }
        for (int i = 0; i < 8; i++)
            v[i] *= 0.35355339f;                           /* (1 / sqrt 8: energy kept) */
    }
    static void householder(float *v)
    {
        float s = 0.0f;
        for (int i = 0; i < 8; i++)
            s += v[i];
        s *= 0.25f;                                        /* (2 / 8) */
        for (int i = 0; i < 8; i++)
            v[i] -= s;
    }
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
        ewLp = 0.0f;
        std::memset(fbS, 0, sizeof fbS);
        dlW = mdW = 0;
        hpS1[0] = hpS1[1] = hpS2[0] = hpS2[1] = 0.0f;
        dsLp[0] = dsLp[1] = 0.0f;
        std::memset(dsX1, 0, sizeof dsX1);
        std::memset(dsPre, 0, sizeof dsPre);
        std::memset(dsPost, 0, sizeof dsPost);
        std::memset(dsDc, 0, sizeof dsDc);
        std::memset(osU, 0, sizeof osU);
        std::memset(osZ, 0, sizeof osZ);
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
        ewLp = flushDn(ewLp);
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
    float dlDip = 1.0f;
    float dlTime[2] = {0.25f, 0.25f};     /* the delay's time, gliding (seconds) */

    std::vector<float> dl[2], md[2];
    Hall hall;
    int dlN = 1, dlW = 0, mdN = 1, mdW = 0, dlFill = 0, mdFill = 0;   /* fill: samples written since the last clear */
    float lfoPh = 0.0f, ph6[2][6] = {}, fbS[2] = {}, bbdLp[2] = {}, bbdWob = 0.0f, ewLp = 0.0f;
    float hpS1[2] = {}, hpS2[2] = {}, dsLp[2] = {}, ringPh = 0.0f;
    float dsX1[2] = {}, dsPre[2] = {}, dsPost[2] = {}, dsDc[2] = {};          /* the distortion's ADAA and filters */
    float osU[2][4][2] = {}, osZ[2][4][2] = {}, osC[4][5] = {}, osFor = 0.0f;  /* its 4x oversampling: up and down filters */
    uint32_t seed = 0x13579BDFu;

    void clearState()
    {
        float keep = tail;
        clear();
        tail = keep;
    }
    /* the BBD's width: the echoes' middle 9 ms late, without its lows, added left and taken off right - L + R stays
     * exactly as without it, so nothing is lost in mono. Outside the loop: it doesn't add up */
    inline void echoWidth(float &yl, float &yr)
    {
        md[0][(size_t)mdW] = 0.5f * (yl + yr);
        const float m = rd(md[0], mdN, mdW, 0.009f * sr);
        mdW = (mdW + 1) & (mdN - 1);
        if (mdFill < mdN)
            mdFill++;
        ewLp += (m - ewLp) * (1.0f - std::exp(-2.0f * PI * 700.0f / sr));
        const float sd = 0.6f * (m - ewLp);
        yl += sd;
        yr -= sd;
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
            float dGain = 1.0f;
            if (type != FX_BBD) dGain = swtd_dl_move(&dlTime[0], &dlDip, t, kt, isr, sr);   /* (a jump dips and is there: no chirp, no bent echo) */
            else dlTime[0] += (t - dlTime[0]) * kt;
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
                float in = 0.5f * (x0 + x1), y = rd(dl[0], dlN, dlW, d) * dGain;
                bbdLp[0] += (y - bbdLp[0]) * eck;
                y = bbdLp[0];
                dl[0][(size_t)dlW] = in + softT(y * fb);
                yl = yr = y;
            } else if (type == FX_DDL_STEREO) {                     /* ping-pong */
                float a = rd(dl[0], dlN, dlW, d) * dGain, b = rd(dl[1], dlN, dlW, d) * dGain;
                bbdLp[0] += (a - bbdLp[0]) * eck;
                bbdLp[1] += (b - bbdLp[1]) * eck;
                a = bbdLp[0];
                b = bbdLp[1];
                dl[0][(size_t)dlW] = 0.5f * (x0 + x1) + b * fb;
                dl[1][(size_t)dlW] = a * fb;
                yl = a;
                yr = b;
            } else {                                               /* BBD: dark and darker with time, saturating */
                float k = eck;
                for (int c = 0; c < 2; c++) {
                    float y = rd(dl[c], dlN, dlW, d);   /* (both sides at the same time: a late right side combs in mono) */
                    bbdLp[c] += (y - bbdLp[c]) * k;
                    float in = c ? x1 : x0;
                    dl[c][(size_t)dlW] = softT((in + bbdLp[c] * fb) * 0.9f) * 1.05f + 1e-9f * rndF(seed);
                    (c ? yr : yl) = bbdLp[c];
                }
                echoWidth(yl, yr);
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
            if (type == FX_CHORUS)                                  /* (measured on a Rev2, its display read from 25 to 88:
                                                                       a straight line, 0.015 Hz a step) */
                rate = maxf(0.045f, CHORUS_HZ * sP1);
            else
                rate = 0.02f + std::pow(sP1 / 255.0f, 2.0f) * 6.0f;
            float depth = sP2 / 127.0f;
            lfoPh += rate * isr;
            if (lfoPh >= 1.0f)
                lfoPh -= 1.0f;
            float ml = 0.5f + 0.5f * std::sin(2.0f * PI * lfoPh), mr = 0.5f + 0.5f * std::sin(2.0f * PI * (lfoPh + 0.25f));
            md[0][(size_t)mdW] = x0 + (type != FX_CHORUS ? fbS[0] : 0.0f);
            md[1][(size_t)mdW] = x1 + (type != FX_CHORUS ? fbS[1] : 0.0f);
            if (type == FX_CHORUS) {
                /* the Rev2's chorus, measured: a triangle, left and right 180 degrees apart, the depth a straight line
                 * (0.14 ms peak to peak a step, read at 27 and 48); the base delay is not measured: 9 ms, just enough
                 * for the full depth */
                float tri = lfoPh < 0.5f ? 2.0f * lfoPh : 2.0f - 2.0f * lfoPh;
                float base = 0.009f * sr, sw = CHORUS_DEPTH * depth * sr;
                yl = rd(md[0], mdN, mdW, base + sw * (tri - 0.5f));
                yr = rd(md[1], mdN, mdW, base + sw * (0.5f - tri));
            } else {
                bool tz = type == FX_FLANGER1;
                float fb = tz ? 0.86f : 0.6f;
                float base = (tz ? 0.0002f : 0.0006f) * sr, sw = (0.0002f + 0.0065f * depth) * sr;
                float a = rd(md[0], mdN, mdW, base + sw * ml), b = rd(md[1], mdN, mdW, base + sw * mr);
                fbS[0] = softT(a * fb);
                fbS[1] = softT(b * fb);
                if (tz) {                                       /* through zero: against the dry, slightly late */
                    a = 0.6f * (a - rd(md[0], mdN, mdW, base + sw * 0.5f));
                    b = 0.6f * (b - rd(md[1], mdN, mdW, base + sw * 0.5f));
                } else {
                    a *= 0.8f;
                    b *= 0.8f;
                }
                yl = a;
                yr = b;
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
            float fb = type == FX_PHASER_HI ? 0.78f : type == FX_PHASER_LO ? 0.35f : 0.6f;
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
            ringPh += f * isr;
            if (ringPh >= 1.0f)
                ringPh -= ringPh >= 2.0f ? 2.0f : 1.0f;
            float c = std::sin(2.0f * PI * ringPh);
            yl = x0 * c;
            yr = x1 * c;
            break;
        }
        case FX_DISTORTION: {
            /* "digital, with an analog character" - voiced like a good analog drive: the highs above about 1.2 kHz
             * and the lows below about 120 Hz driven less (no fizz, no spiky edges, the bass stays round), an
             * asymmetric tube-like curve (even harmonics) computed with its antiderivative (ADAA) at four times the
             * rate (no aliasing hash even at full gain), the DC it makes removed, then TONE */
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
            /* (in double: the difference of two large antiderivatives over a tiny step loses its digits in float -
             *  that was a fine crackle at high gain, -39 dB; in double it is gone) */
            auto lc = [](double v) { double a = std::fabs(v); return a + std::log1p(std::exp(-2.0 * a)) - 0.6931471805599453; };   /* log cosh */
            auto F = [&](double v) { return lc(v + (double)bias) - v * (double)tb; };                                            /* its antiderivative */
            for (int c = 0; c < 2; c++) {
                float x = c ? x1 : x0;
                dsPre[c] += (x - dsPre[c]) * kPre;                   /* (below 1.2 kHz) */
                dsLp[c] += (x - dsLp[c]) * kLow;                     /* (below 120 Hz) */
                float hiPart = x - dsPre[c], low = dsLp[c];
                float vIn = (x - low * 0.55f - hiPart * 0.55f) * g;   /* (the lows less driven, the highs too: a saw's edge stays an edge, not a spike) */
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
                        u = (float)((F(v) - F(dsX1[c])) / ((double)v - (double)dsX1[c]));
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
