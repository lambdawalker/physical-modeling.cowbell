#pragma once
// ES-15 handheld recording, 44.1 kHz. Modal approximation, no sampled playback.
// Signed weights model the relative polarity of the excited shell faces.
// The short opposing mode softens the onset. The longer pair beats in the tail.
struct BarrioMode { double hz, loss, mouth, body; };
constexpr BarrioMode barrioModes[] = {
    {483.8,34,   2.15, .125},
    {480.2,94,  -2.20,-.085},
    {465.0, 9,   .204, .012},
    {481.3,10,   .163, .004},
    {443.5,17,  -.115,-.016},
    {829,  16,   .014, .033},
    {1125, 14,   .013, .016},
    {1248, 60,   .048, .089},
    {1396, 96,   .136, .272},
    {2093, 83,   .034, .091},
    {2279, 31,   .021, .154},
    {2715, 17,   .021, .057},
    {3412, 23,   .024, .076},
    {3606, 61,   .042, .128},
    {4378, 68,   .021, .104},
    {4950, 36,   .017, .064}
};
