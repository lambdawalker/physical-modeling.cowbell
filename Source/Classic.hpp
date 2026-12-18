// SPDX-License-Identifier: MIT
#pragma once
#include <array>

// The original designs keep their reference pitches. Use the behavior of the
// demo bells as a guide to mode splitting, the bright body tap and early loss.
// These are design choices, not measurements of a particular production bell.
struct ClassicVoice {
    double pair, pairGain, early, ring, body, knock, mouthNoise, bodyNoise;
};
constexpr ClassicVoice classicVoices[]={
//  Nearby mode    early  ring  body  knock    contact levels
    { .919,.38,    .39, 1.13,  .69, 1.05,   .104,.230}, // Original
    { .908,.41,    .55, 1.05,  .58, 1.08,   .083,.196}, // Bongo
    {1.108,.43,    .62, 1.08,  .74, 1.06,   .103,.211}, // Timbale
    { .909,.52,    .41, 1.22,  .89,  .93,   .067,.163}, // Mambo
    {1.055,.53,    .58, 1.08,  .58, 1.11,   .087,.202}, // Black Beauty
    { .924,.46,    .52, 1.18,  .62, 1.10,   .076,.176}, // Black Beauty Sr
    {1.012,.20,    .13,  .94,  .63,  .60,   .028,.071}, // Glacier
    { .979,.27,    .16,  .96,  .70,  .76,   .024,.064}, // Blue Hour
    {1.038,.32,    .47, 1.15,  .76,  .90,   .041,.098}, // Porcelain
    { .894,.33,    .38, 1.25,  .61, 1.53,   .062,.135}, // Ironwood
    {1.017,.43,    .32, 1.04,  .69,  .94,   .071,.165}, // Sunset
    {1.081,.25,    .51, 1.08,  .57, 1.06,   .079,.158}, // Silverline
    { .928,.38,    .43, 1.20,  .78,  .94,   .067,.166}, // Cobre
    { .938,.36,    .40, 1.13,  .50, 1.11,   .085,.174}, // North Star
};
constexpr int classicCount=sizeof(classicVoices)/sizeof(classicVoices[0]);
static_assert(bells[classicCount].barrio);

// Relative frequency, loss, early damping and signed excitation. Both strikes
// share the same resonators. The stick on the back favors bending modes that
// the wide lip excites only weakly. Some of these modes outlast the low pair.
struct ClassicMode {double ratio,loss,early,mouth,body;};
constexpr ClassicMode classicModes[]={
    {1,    1.00, .81, 1.00, .17},
    {0,    1.21,1.27,  .49,-.19},
    {0,    1.62,1.16, -.38, .23},
    {2.19, 1.08, .78, -.23, .50},
    {2.74, 1.17, .98,  .22,-.55},
    {3.36, 1.59,1.63,  .16, .21},
    {3.97, 1.32, .90, -.19, .36},
    {4.31, 1.92,1.68,  .11,-.24},
    {5.16, 1.18,1.19, -.13, .37},
    {6.24, 1.71,1.32,  .12,-.26},
    {7.51, 1.53,1.36, -.11,-.24},
    {8.29, 2.52,1.86,  .10, .22},
    {9.87, 2.04,1.50, -.08, .19},
    {11.6, 3.41,1.95,  .08,-.17},
    {13.27,3.04,1.68,  .07, .15},
    {15.51,4.21,2.12, -.06, .13}
};
constexpr auto classicBanks=[]{
    std::array<ShellBank,classicCount> banks{};
    for(int index=0;index<classicCount;index++){
        auto& bank=banks[index];
        auto& bell=bells[index];
        auto& voice=classicVoices[index];
        bank.mouthNoise=voice.mouthNoise;
        bank.bodyNoise=voice.bodyNoise;
        for(int i=0;i<16;i++){
            auto mode=classicModes[i];
            double ratio=mode.ratio;
            if(i==1)ratio=bell.secondMode;
            if(i==2){ratio=voice.pair;mode.mouth=-voice.pairGain;}
            if(i>=3)ratio*=bell.spread;
            double loss=6.907755*mode.loss/bell.seconds;
            if(i>=3)loss/=voice.ring*bell.highLife;
            double gain=i>=3?bell.highGain*voice.knock:i?bell.lowPair:1.;
            bank.modes[i]={bell.hz*ratio,loss,voice.early*mode.early,
                gain*mode.mouth,gain*voice.body*bell.bodyGain*mode.body};
        }
    }
    return banks;
}();
