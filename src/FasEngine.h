#pragma once

// FASVAKT · ljudmotorn. Ren C++ utan JUCE, så den kan testas för sig (tests/engine_test.cpp).
//
// FASVAKT ligger på basen och lyssnar på kicken via sidechain. Den mäter hela tiden hur kickens och basens
// botten drar mot varandra och rättar basen så att de drar åt samma håll:
//   VÄNDER   polariteten vänds om det ger mer botten
//   FLYTTAR  basen fördröjs några millisekunder tills vågorna ligger rätt
//   MONO     botten under en brytpunkt läggs i mitten
// Ratten (LÅS) bestämmer hur långt den får gå: först bara mono och vändning, sedan allt längre flytt.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <vector>

namespace fas
{
enum Mode { Sub = 0, Bas = 1, Bred = 2 };   // vilket område som vaktas: under 90, 160 eller 300 Hz

struct Settings
{
    float amount  = 0.0f;   // LÅS: den stora ratten, 0..1
    int   mode    = Bas;
    float troghet = 1.5f;   // sekunder: hur länge den lyssnar innan den bestämmer sig (0,3..5)
    bool  frys    = false;  // behåll rättningen som den är
    float outDb   = 0.0f;
    float monoHz  = 120.0f; // MONO: botten under den här frekvensen läggs i mitten (under 20 = av)
    float maxMs   = 12.0f;  // MAX: så långt basen högst får flyttas med ratten i topp (0..15 ms)
    float extraMs = 0.0f;   // EXTRA: egen finjustering som läggs ovanpå vaktens flytt (0..5 ms)
    int   pol     = 0;      // 0 = vakten väljer polaritet, 1 = alltid normal, 2 = alltid vänd
    bool  hor     = false;  // HÖR BOTTEN: lyssna bara på det vaktade området, kick + rättad bas
};

struct Meters
{
    std::atomic<float> gainDb { 0.0f };    // så mycket botten som vunnits där kick och bas möts
    std::atomic<float> delayMs { 0.0f };
    std::atomic<float> mono { 0.0f };      // 0..1
    std::atomic<bool> flipped { false }, kick { false };
};

constexpr int kMaxLags = 96;

class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        dec = std::max (1, (int) std::lround (sr / 3000.0));
        srd = sr / (double) dec;
        numLags = std::min (kMaxLags, (int) std::ceil (0.015 * srd) + 1);
        hist.assign (256, 0.0f);
        lineLen = (int) (0.035 * sr) + 8;
        lineL.assign ((size_t) lineLen, 0.0f);
        lineR.assign ((size_t) lineLen, 0.0f);
        reset();
    }

    void reset()
    {
        std::fill (hist.begin(), hist.end(), 0.0f);
        std::fill (lineL.begin(), lineL.end(), 0.0f);
        std::fill (lineR.begin(), lineR.end(), 0.0f);
        for (auto& r : R) r = 0.0;
        Ek = Eb = 0.0;
        for (auto& f : kf) f = 0.0f;
        for (auto& f : bf) f = 0.0f;
        z1 = z2 = 0.0f; kickPeak = 0.0f; EbK = 0.0;
        accK = accB = 0.0f; accN = 0; histPos = 0; linePos = 0; decide = 0;
        curLag = newLag = 0; curD = newD = 0; curSign = newSign = 1.0f; fade = 1.0f; kickEnv = 0.0f; hf[0] = hf[1] = 0.0f;
    }

    // Glöm det som mätts och börja om (knappen NOLLA). Rättningen går tillbaka till noll.
    void forget()
    {
        for (auto& r : R) r = 0.0;
        Ek = Eb = EbK = 0.0;
        startFade (0, 1.0f, extra);
    }

    // L/R är basen (rättas på plats). scL/scR är kicken och får vara nullptr.
    void process (float* L, float* R_, const float* scL, const float* scR, int n, const Settings& s, Meters* meters)
    {
        const float a = std::max (0.0f, std::min (1.0f, s.amount));
        const float fc = s.mode == Sub ? 90.0f : (s.mode == Bas ? 160.0f : 300.0f);
        const float lpC = 1.0f - (float) std::exp (-2.0 * 3.14159265358979 * (double) fc / sr);
        const double forgetC = std::exp (-1.0 / ((double) std::max (0.3f, std::min (5.0f, s.troghet)) * srd));
        const float fadeStep = 1.0f / (float) (0.04 * sr);
        const float outG = std::pow (10.0f, s.outDb * 0.05f);
        // rattens steg: mono och vändning direkt, sedan får basen flyttas allt längre (upp till 12 ms)
        const bool active = a > 0.02f;
        const double maxSec = 0.001 * (double) std::max (0.0f, std::min (15.0f, s.maxMs));
        const int maxLag = active ? std::min (numLags - 1, (int) std::lround (maxSec * (double) (a * a) * srd)) : 0;
        const float monoAmt = active && s.monoHz >= 20.0f ? 1.0f : 0.0f;
        const float monoHz = std::max (20.0f, std::min (250.0f, s.monoHz));
        extra = active ? (int) std::lround (0.001 * (double) std::max (0.0f, std::min (5.0f, s.extraMs)) * sr) : 0;
        pol = s.pol;
        // finjusteringen ändrad: gå mjukt över till det nya läget
        if (fade >= 1.0f && newD != newLag * dec + extra) startFade (newLag, newSign, extra);
        // högpass på sidosignalen (2:a ordningen): det som skiljer vänster från höger tas bort under brytpunkten
        const double w0 = 2.0 * 3.14159265358979 * (double) monoHz / sr, cw = std::cos (w0), al = std::sin (w0) / 1.41421356;
        const float hb0 = (float) ((1.0 + cw) * 0.5 / (1.0 + al)), hb1 = (float) (-(1.0 + cw) / (1.0 + al)), hb2 = hb0;
        const float ha1 = (float) (-2.0 * cw / (1.0 + al)), ha2 = (float) ((1.0 - al) / (1.0 + al));
        const float kickFall = (float) std::exp (-1.0 / (0.03 * sr));
        const float peakFall = (float) std::exp (-1.0 / (4.0 * sr));

        for (int i = 0; i < n; ++i)
        {
            const float inL = L[i], inR = R_[i];
            const float k = scL != nullptr ? 0.5f * (scL[i] + (scR != nullptr ? scR[i] : scL[i])) : 0.0f;
            const float b = 0.5f * (inL + inR);

            // --- mät: samma lågpass på kick och bas, sedan ner till ca 3 kHz
            kf[0] += lpC * (k - kf[0]); kf[1] += lpC * (kf[0] - kf[1]);
            bf[0] += lpC * (b - bf[0]); bf[1] += lpC * (bf[0] - bf[1]);
            kickEnv = std::max (std::abs (kf[1]), kickEnv * kickFall);
            kickPeak = std::max (kickEnv, kickPeak * peakFall);
            accK += kf[1]; accB += bf[1];
            if (++accN >= dec)
            {
                const float kd = accK / (float) dec, bd = accB / (float) dec;
                accK = accB = 0.0f; accN = 0;
                histPos = (histPos + 1) & 255;
                hist[(size_t) histPos] = bd;
                if (! s.frys)
                {
                    // hur väl kicken stämmer med basen vid varje fördröjning av basen
                    for (int t = 0; t < numLags; ++t)
                        R[t] = R[t] * forgetC + (double) kd * (double) hist[(size_t) ((histPos - t) & 255)];
                    Ek = Ek * forgetC + (double) kd * kd;
                    Eb = Eb * forgetC + (double) bd * bd;
                    EbK = EbK * forgetC + (kickEnv > 0.15f * kickPeak ? (double) bd * bd : 0.0);

                    if (++decide >= 48)
                    {
                        decide = 0;
                        choose (maxLag, active);
                    }
                }
            }

            // --- rätta: fördröj och vänd basen, med mjuk övergång när läget byts
            lineL[(size_t) linePos] = inL;
            lineR[(size_t) linePos] = inR;
            float yL, yR;
            {
                const int d0 = curD, d1 = newD;
                const int p0 = (linePos - d0 + lineLen) % lineLen, p1 = (linePos - d1 + lineLen) % lineLen;
                if (fade >= 1.0f)
                {
                    yL = lineL[(size_t) p1] * newSign; yR = lineR[(size_t) p1] * newSign;
                }
                else
                {
                    // jämn effekt genom övergången, så att en vändning inte blir ett hål
                    const float g1 = std::sin (1.5707963f * fade), g0 = std::cos (1.5707963f * fade);
                    yL = lineL[(size_t) p0] * curSign * g0 + lineL[(size_t) p1] * newSign * g1;
                    yR = lineR[(size_t) p0] * curSign * g0 + lineR[(size_t) p1] * newSign * g1;
                    fade += fadeStep;
                    if (fade >= 1.0f) { fade = 1.0f; curLag = newLag; curD = newD; curSign = newSign; }
                }
            }
            linePos = (linePos + 1) % lineLen;

            // --- MONO: botten under brytpunkten läggs i mitten
            if (monoAmt > 0.0f)
            {
                const float mid = 0.5f * (yL + yR), side = 0.5f * (yL - yR);
                const float hp = hb0 * side + z1;
                z1 = hb1 * side - ha1 * hp + z2;
                z2 = hb2 * side - ha2 * hp;
                const float sideOut = side + (hp - side) * monoAmt;
                yL = mid + sideOut;
                yR = mid - sideOut;
            }

            // det vaktade området efter rättningen: för HÖR BOTTEN och för rutan som visar ljudet
            {
                const float yM = 0.5f * (yL + yR);
                hf[0] += lpC * (yM - hf[0]); hf[1] += lpC * (hf[0] - hf[1]);
            }
            pkKick   = std::max (pkKick, std::abs (kf[1]));
            pkAfter  = std::max (pkAfter, std::abs (kf[1] + hf[1]));
            pkBefore = std::max (pkBefore, std::abs (kf[1] + bf[1]));
            if (s.hor) yL = yR = kf[1] + hf[1];   // HÖR BOTTEN: bara kicken och den rättade basen i botten
            L[i] = yL * outG;
            R_[i] = yR * outG;
        }

        if (meters != nullptr)
        {
            const bool kickOn = kickPeak > 1.0e-4f;
            const double before = Ek + EbK + 2.0 * R[0];
            const int lagNow = std::min (numLags - 1, (int) std::lround ((double) newD / (double) dec));
            const double after  = Ek + EbK + 2.0 * (double) newSign * R[lagNow];
            float g = 0.0f;
            if (Ek > 1.0e-12 && Eb > 1.0e-12 && before > 1.0e-14 && after > 1.0e-14)
                g = (float) (10.0 * std::log10 (after / before));
            meters->gainDb.store (std::max (-24.0f, std::min (24.0f, g)));
            meters->delayMs.store ((float) newD * 1000.0f / (float) sr);
            meters->flipped.store (newSign < 0.0f);
            meters->mono.store (monoAmt);
            meters->kick.store (kickOn);
        }
    }

    int lagSamples() const { return newD; }

    // Topparna i det vaktade området sedan förra frågan: kicken, summan efter rättning, summan före.
    void takePeaks (float& kick, float& after, float& before)
    {
        kick = pkKick; after = pkAfter; before = pkBefore;
        pkKick = pkAfter = pkBefore = 0.0f;
    }
    bool flipped() const { return newSign < 0.0f; }

private:
    void startFade (int lag, float sign, int extraSamples)
    {
        const int d = lag * dec + extraSamples;
        if (d == newD && sign == newSign) { newLag = lag; return; }
        if (fade < 1.0f) return;          // en övergång i taget
        curLag = newLag; curD = newD; curSign = newSign;
        newLag = lag; newD = d; newSign = sign;
        fade = 0.0f;
    }

    // Välj den fördröjning och polaritet som ger mest botten där kick och bas möts.
    void choose (int maxLag, bool active)
    {
        if (! active) { startFade (0, 1.0f, 0); return; }
        const double scale = std::sqrt (Ek * Eb);
        if (scale < 1.0e-10) return;       // ingen kick eller ingen bas: rör inget

        int bestLag = 0; float bestSign = 1.0f; double best = -1.0e30;
        for (int t = 0; t <= maxLag; ++t)
        {
            // en liten kostnad för lång flytt: välj den kortaste som gör jobbet
            const double w = 1.0 - 0.15 * (double) t / (double) std::max (1, numLags - 1);
            for (float sg : { 1.0f, -1.0f })
            {
                if ((pol == 1 && sg < 0.0f) || (pol == 2 && sg > 0.0f)) continue;   // låst polaritet
                const double score = (double) sg * R[t] * w;
                if (score > best) { best = score; bestLag = t; bestSign = sg; }
            }
        }
        const double wCur = 1.0 - 0.15 * (double) newLag / (double) std::max (1, numLags - 1);
        const bool polOk = pol == 0 || (pol == 1 && newSign > 0.0f) || (pol == 2 && newSign < 0.0f);
        const double cur = newLag <= maxLag && polOk ? (double) newSign * R[newLag] * wCur : -1.0e30;
        // byt bara när det nya läget är tydligt bättre, så att den inte hoppar fram och tillbaka
        if (best > cur + 0.08 * scale) startFade (bestLag, bestSign, extra);
    }

    double sr = 48000.0, srd = 3000.0;
    int dec = 16, numLags = 37;
    std::vector<float> hist, lineL, lineR;
    int lineLen = 0, linePos = 0, histPos = 0, accN = 0, decide = 0;
    double R[kMaxLags] {};
    double Ek = 0.0, Eb = 0.0, EbK = 0.0;   // EbK: basens energi bara medan kicken ljuder (för mätaren)
    float kf[2] {}, bf[2] {};
    float z1 = 0, z2 = 0, accK = 0, accB = 0, kickEnv = 0, kickPeak = 0;
    int curLag = 0, newLag = 0, curD = 0, newD = 0, extra = 0, pol = 0;
    float hf[2] {};
    float pkKick = 0, pkAfter = 0, pkBefore = 0;
    float curSign = 1.0f, newSign = 1.0f, fade = 1.0f;
};
} // namespace fas
