// FASVAKT · motortest. Körs utan JUCE:  g++ -std=c++17 -O2 -Isrc tests/engine_test.cpp -o engine_test && ./engine_test
#include "FasEngine.h"
#include <cstdio>
#include <string_view>
#include <vector>

static int fails = 0;
#define CHECK(x) do { if (! (x)) { std::printf ("FEL: %s (rad %d)\n", #x, __LINE__); ++fails; } } while (0)

static const double kPi = 3.14159265358979;

// kick: 50 Hz som klingar av, på varje fjärdedel i 130 BPM
static void kick (std::vector<float>& v, double sr, double hz)
{
    const double beat = sr * 60.0 / 130.0;
    for (size_t i = 0; i < v.size(); ++i)
    {
        const double t = std::fmod ((double) i, beat) / sr;
        v[i] = (float) (std::sin (2.0 * kPi * hz * t) * std::exp (-t * 12.0)) * 0.8f;
    }
}
// bas: liggande ton, fasen räknas om på varje slag så att den alltid möter kicken likadant
static void bass (std::vector<float>& v, double sr, double hz, double phaseRad, float sign)
{
    const double beat = sr * 60.0 / 130.0;
    for (size_t i = 0; i < v.size(); ++i)
    {
        const double t = std::fmod ((double) i, beat) / sr;
        v[i] = sign * (float) std::sin (2.0 * kPi * hz * t + phaseRad) * 0.5f * (float) std::min (1.0, t * 200.0);
    }
}
// energin i summan kick + bas under kickens första 150 ms, sista sekunden
static double sumEnergy (const std::vector<float>& k, const std::vector<float>& b, double sr)
{
    const double beat = sr * 60.0 / 130.0;
    double e = 0;
    for (size_t i = k.size() - (size_t) sr; i < k.size(); ++i)
        if (std::fmod ((double) i, beat) / sr < 0.15) e += ((double) k[i] + b[i]) * ((double) k[i] + b[i]);
    return e;
}
static void run (fas::Engine& e, std::vector<float>& L, std::vector<float>& R, const std::vector<float>* k, const fas::Settings& s, fas::Meters& m)
{
    for (size_t pos = 0; pos < L.size(); pos += 64)
    {
        const int n = (int) std::min<size_t> (64, L.size() - pos);
        e.process (L.data() + pos, R.data() + pos, k ? k->data() + pos : nullptr, k ? k->data() + pos : nullptr, n, s, &m);
    }
}

int main()
{
    using namespace fas;
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        const size_t n = (size_t) (sr * 8.0);
        std::vector<float> k (n);
        kick (k, sr, 50.0);

        struct Fall { const char* namn; double fas; float tecken; };
        const Fall fall[] = { { "i fas", 0.0, 1.0f }, { "vänd", 0.0, -1.0f }, { "90 grader efter", -kPi / 2, 1.0f },
                              { "90 grader före", kPi / 2, 1.0f }, { "135 grader", kPi * 0.75, 1.0f }, { "vänd + 60", kPi / 3, -1.0f } };
        for (const auto& f : fall)
        {
            std::vector<float> b (n);
            bass (b, sr, 50.0, f.fas, f.tecken);
            auto L = b, R = b;
            Engine e; e.prepare (sr);
            Meters m; Settings s; s.amount = 1.0f; s.mode = Bas; s.troghet = 1.0f;
            run (e, L, R, &k, s, m);
            bool ok = true; for (float v : L) ok = ok && std::isfinite (v);
            CHECK (ok);
            const double before = sumEnergy (k, b, sr), after = sumEnergy (k, L, sr);
            const double dB = 10.0 * std::log10 (after / before);
            if (sr == 48000.0)
                std::printf ("%-16s före %7.1f  efter %7.1f  vinst %+5.1f dB  (mätare %+5.1f dB, flytt %.1f ms, vänd %d)\n",
                             f.namn, before, after, dB, m.gainDb.load(), m.delayMs.load(), (int) m.flipped.load());
            CHECK (after >= before * 0.98);                       // aldrig sämre
            if (std::string_view (f.namn) != "i fas") CHECK (dB > 1.0);   // tydligt bättre när det var fel
            if (std::string_view (f.namn) == "i fas") CHECK (e.lagSamples() == 0 && ! e.flipped());
            if (std::string_view (f.namn) == "vänd")  CHECK (e.flipped());
        }

        // ratten på noll = orört ljud
        {
            std::vector<float> b (n); bass (b, sr, 50.0, kPi * 0.75, 1.0f);
            auto L = b, R = b;
            Engine e; e.prepare (sr); Meters m; Settings s; s.amount = 0.0f;
            run (e, L, R, &k, s, m);
            double diff = 0; for (size_t i = 0; i < n; ++i) diff = std::max (diff, (double) std::abs (L[i] - b[i]));
            CHECK (diff < 1.0e-6);
        }
        // ingen kick på sidechain: basen flyttas och vänds inte
        {
            std::vector<float> b (n); bass (b, sr, 50.0, kPi * 0.75, 1.0f);
            auto L = b, R = b;
            Engine e; e.prepare (sr); Meters m; Settings s; s.amount = 1.0f;
            run (e, L, R, nullptr, s, m);
            CHECK (e.lagSamples() == 0 && ! e.flipped() && ! m.kick.load());
        }
        // MONO: bas som ligger i motfas mellan sidorna blir mindre i botten, och mittsignal rörs inte
        {
            std::vector<float> b (n); bass (b, sr, 50.0, 0.0, 1.0f);
            auto L = b, R = b;
            for (auto& v : R) v = -v;
            Engine e; e.prepare (sr); Meters m; Settings s; s.amount = 0.5f;
            run (e, L, R, nullptr, s, m);
            double side = 0, sideIn = 0;
            for (size_t i = n / 2; i < n; ++i) { side += std::abs (L[i] - R[i]); sideIn += std::abs (2.0f * b[i]); }
            CHECK (side < sideIn * 0.5);
        }
        // FRYS: rättningen står kvar även när basen byter fas
        {
            std::vector<float> b (n); bass (b, sr, 50.0, 0.0, -1.0f);
            auto L = b, R = b;
            Engine e; e.prepare (sr); Meters m; Settings s; s.amount = 1.0f; s.troghet = 1.0f;
            run (e, L, R, &k, s, m);
            CHECK (e.flipped());
            s.frys = true;
            std::vector<float> b2 (n); bass (b2, sr, 50.0, 0.0, 1.0f);
            auto L2 = b2, R2 = b2;
            run (e, L2, R2, &k, s, m);
            CHECK (e.flipped());
        }
    }
    // låst polaritet, finjustering och HÖR BOTTEN
    {
        const double sr = 48000.0; const size_t n = (size_t) (sr * 6.0);
        std::vector<float> k (n), b (n);
        kick (k, sr, 50.0); bass (b, sr, 50.0, 0.0, -1.0f);
        {   // POL NORMAL: en vänd bas får inte vändas, vakten flyttar den i stället
            auto L = b, R = b; Engine e; e.prepare (sr); Meters m; Settings s; s.amount = 1.0f; s.troghet = 1.0f; s.pol = 1;
            run (e, L, R, &k, s, m);
            CHECK (! e.flipped());
            CHECK (sumEnergy (k, L, sr) > sumEnergy (k, b, sr) * 1.5);
        }
        {   // MAX 0 ms: bara vändning, ingen flytt
            std::vector<float> b2 (n); bass (b2, sr, 50.0, kPi * 0.75, 1.0f);
            auto L = b2, R = b2; Engine e; e.prepare (sr); Meters m; Settings s; s.amount = 1.0f; s.maxMs = 0.0f;
            run (e, L, R, &k, s, m);
            CHECK (e.lagSamples() == 0);
        }
        {   // EXTRA 2 ms på en bas som redan ligger rätt: flytten blir just 2 ms
            std::vector<float> b3 (n); bass (b3, sr, 50.0, 0.0, 1.0f);
            auto L = b3, R = b3; Engine e; e.prepare (sr); Meters m; Settings s; s.amount = 1.0f; s.extraMs = 2.0f;
            run (e, L, R, &k, s, m);
            CHECK (e.lagSamples() == 96);
        }
        {   // HÖR BOTTEN: ändligt, och diskant in ger nästan inget ut
            std::vector<float> hi (n);
            for (size_t i = 0; i < n; ++i) hi[i] = (float) std::sin (2.0 * kPi * 4000.0 * (double) i / sr) * 0.5f;
            auto L = hi, R = hi; Engine e; e.prepare (sr); Meters m; Settings s; s.amount = 0.5f; s.hor = true;
            run (e, L, R, nullptr, s, m);
            float pk = 0; for (size_t i = n / 2; i < n; ++i) pk = std::max (pk, std::abs (L[i]));
            CHECK (std::isfinite (pk) && pk < 0.01f);
        }
    }
    std::printf (fails == 0 ? "ALLT OK\n" : "%d FEL\n", fails);
    return fails == 0 ? 0 : 1;
}
