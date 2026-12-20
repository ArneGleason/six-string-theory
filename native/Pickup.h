#pragma once
#include "Plate.h"

namespace sst {
// Distances are fractions of the open scale, measured from the bridge.
// Width is the standard deviation of one coil's magnetic sensing region.
// Resonance and Q approximate a pickup loaded by its pots and cable.
struct Pickup {
    const char* name;
    double position, slant, width, separation, resonance, quality, gain;

    double read(int string,int harmonic,double length,double hz) const {
        if (!resonance) return std::sin(position*pi*harmonic);
        double w=pi*harmonic/length;
        double centre=position+slant*(.5-string*.2);
        double spatial=std::sin(w*centre)*std::exp(-.5*sq(w*width));
        // Average the signed motion at the two rows of a humbucker.
        if (separation) spatial*=std::cos(w*separation*.5);
        // Evaluate the loaded low-pass magnitude at the actual partial,
        // including stiffness and beating partners, before summing strings.
        double ratio=hz/resonance;
        return gain*spatial/std::sqrt(sq(1-sq(ratio))+sq(ratio/quality));
    }
};

// Append-only host order. Original uses the unmodified point readout.
inline constexpr Pickup pickups[]={
    {"Original",            .210, 0,    0,     0,    0,    0,    1},
    {"Single Coil - Bridge",.064, .018, .007,  0,    4300, 1.48, 1.30},
    {"Single Coil - Middle",.143, 0,    .007,  0,    4050, 1.40, 1.01},
    {"Single Coil - Neck",  .210, 0,    .007,  0,    3800, 1.36, .96},
    {"Humbucker - Bridge",  .073, 0,    .009,  .029, 2750, 1.27, 1.39},
    {"Humbucker - Middle",  .141, 0,    .009,  .029, 2550, 1.22, 1.14},
    {"Humbucker - Neck",    .205, 0,    .009,  .029, 2350, 1.17, 1.07}
};
}
