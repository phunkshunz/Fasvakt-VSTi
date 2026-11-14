#pragma once

// Rutan som visar ljudet: datat. Ljudtråden skriver med push(), panelen läser (Skop.h ritar).
// De senaste två sekunderna, 240 punkter.

#include <algorithm>
#include <atomic>

namespace skop
{
struct Data
{
    enum { N = 240 };
    std::atomic<int> w { 0 };
    float a[N] {}, b[N] {}, c[N] {};

    void prepare (double sr) { per = std::max (1, (int) (sr * 2.0 / (double) N)); accA = accB = accC = 0.0f; accN = 0; }

    // pa = grå yta (ljud in), pb = orange linje (ljud ut), pc = turkos linje 0..1, n = antal sampel
    void push (float pa, float pb, float pc, int n)
    {
        accA = std::max (accA, pa); accB = std::max (accB, pb); accC = pc;
        accN += n;
        if (accN >= per)
        {
            const int i = w.load();
            a[i] = accA; b[i] = accB; c[i] = accC;
            w.store ((i + 1) % N);
            accA = accB = 0.0f; accN = 0;
        }
    }

private:
    int per = 400, accN = 0;
    float accA = 0, accB = 0, accC = 0;
};
} // namespace skop
