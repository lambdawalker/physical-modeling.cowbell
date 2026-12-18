#pragma once
// ES-15 handheld recording, 44.1 kHz. Modal approximation, no sampled playback.
// Signed weights model the relative polarity of the excited shell faces.
// The short opposing mode softens the onset. The longer pair beats in the tail.
struct BarrioMode { double hz, loss, mouth, body; };
constexpr BarrioMode barrioModes[] = {
    {483.8,31,   2.15, .125},
    {480.2,83,  -2.20,-.085},
    {465.0, 9,   .204, .012},
    {481.3,10,   .163, .004},
    {443.5,17,  -.180,-.016},
    {832,  10,   .016, .041},
    {1125, 14,   .013, .016},
    {1248, 40,   .050, .073},
    {1396, 61,   .195, .164},
    {2208, 57,   .053, .083},
    {2279, 28,   .012, .171},
    {2715, 15,   .017, .060},
    {3412, 20,   .013, .083},
    {3606, 49,   .040, .110},
    {4378, 38,   .028, .091},
    {4950, 24,   .017, .058}
};
