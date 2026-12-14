#pragma once
/* The output stage taken over from OBERBUERGERMEISTER (12.12.2026): what makes a big chord come out like an analogue
 * desk and not like a digital clipper.
 *   - a little weight under 120 Hz, the top rounded only far past full level (a line stage, clean for chords);
 *   - a guard against shrill highs: only when the part over about 6 kHz alone is loud is it turned down (ear-friendly);
 *   - a limiter that rides the gain (down within a millisecond, up again over 150 ms) instead of shaping the wave:
 *     a loud chord comes out quieter, never distorted - the soft knee is only the last safety, never past -3 dBFS.
 * Before, the output was a waveshaper at -2 dB: every chord over it got intermodulation (the "digital grit"). */
#include <cmath>
#include <cstring>

namespace swtdout
{
inline float softT(float x)
{
    if (x > 3.0f)
        return 1.0f;
    if (x < -3.0f)
        return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}
/* clean up to t, then a soft knee that never passes c */
inline float knee(float x, float t, float c)
{
    float a = x < 0.0f ? -x : x;
    if (a <= t)
        return x;
    float r = c - t, y = t + r * softT((a - t) / r);
    return x < 0.0f ? -y : y;
}
inline float flushDn(float x) { return std::fabs(x) < 1e-15f ? 0.0f : x; }

/* the mixer before the filter, run hot as on the analogue originals: pushed, it rounds off a little lopsided (even
 * harmonics: rasp and weight when the oscillators are up, clean when they are down) */
inline float hotMix(float in)
{
    float hot = in * 1.12f;
    return 1.5f * softT((hot + 0.05f * hot * hot) * (1.0f / 1.5f));
}

struct AnalogOut
{
    float warmL = 0, warmR = 0, warmK = 0.01f;
    float hfE = 0, hfK = 0.5f, hfLP[2][3] = {};
    float limG = 1.0f, limK = 0.001f, limA = 0.03f;

    void prepare(float sr)
    {
        const float PI = 3.14159265f;
        warmK = 1.0f - std::exp(-2.0f * PI * 120.0f / sr);
        hfK = 1.0f - std::exp(-2.0f * PI * 6000.0f / sr);
        limK = 1.0f - std::exp(-1.0f / (0.15f * sr));
        limA = 1.0f - std::exp(-1.0f / (0.0008f * sr));
        reset();
    }
    void reset()
    {
        warmL = warmR = hfE = 0.0f;
        std::memset(hfLP, 0, sizeof hfLP);
        limG = 1.0f;
    }
    /* true once after a sample that was not a number: the caller resets its voices, filters and effects too */
    bool tookNaN()
    {
        const bool t = tripped;
        tripped = false;
        return t;
    }
    bool tripped = false;
    /* warm: false where the synth has its own warmth stage earlier (only the guard and the limiter then) */
    void process(float *L, float *R, int n, bool warm = true)
    {
        for (int i = 0; i < n; i++) {
            float l = L[i], r = R[i];
            if (warm) {
                warmL += (l - warmL) * warmK;
                warmR += (r - warmR) * warmK;
                l = knee(l + 0.22f * warmL, 0.9f, 1.3f);
                r = knee(r + 0.22f * warmR, 0.9f, 1.3f);
            }
            if (!std::isfinite(l) || !std::isfinite(r)) {
                reset();
                l = r = 0.0f;
                tripped = true;   /* (the synth resets what fed it: tookNaN()) */
            }
            /* (the lows: three one-poles at 6 kHz, 18 dB an octave; the highs what is left) */
            float lo[2] = {l, r};
            for (int c = 0; c < 2; c++)
                for (int st = 0; st < 3; st++) {
                    hfLP[c][st] += (lo[c] - hfLP[c][st]) * hfK;
                    lo[c] = hfLP[c][st];
                }
            float hl = l - lo[0], hr = r - lo[1], a = std::fmax(std::fabs(hl), std::fabs(hr));
            hfE = a > hfE ? hfE + (a - hfE) * 0.02f : hfE * 0.9995f;
            float cut = std::fmin(std::fmax((hfE - 0.25f) * 2.5f, 0.0f), 0.85f);
            l -= cut * hl;
            r -= cut * hr;
            float pk = std::fmax(std::fabs(l), std::fabs(r));
            float want = pk > 0.62f ? 0.62f / pk : 1.0f;
            limG += (want - limG) * (want < limG ? limA : limK);
            L[i] = knee(l * limG, 0.67f, 0.708f);
            R[i] = knee(r * limG, 0.67f, 0.708f);
        }
        warmL = flushDn(warmL);
        warmR = flushDn(warmR);
        hfE = flushDn(hfE);
        for (auto &c : hfLP)
            for (float &v : c)
                v = flushDn(v);
    }
};
} // namespace swtdout
