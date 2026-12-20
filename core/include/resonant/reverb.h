#pragma once

// Small feedback delay network: 8 delay lines mixed by a Hadamard matrix, with
// a low-pass in each loop so the tail darkens as it decays instead of turning
// into metallic hiss. Part of the core because the browser has no DAW to add
// space, and both targets must sound the same.

#include <array>
#include <vector>

namespace resonant {

class Reverb {
public:
    static constexpr int kLines = 8;

    void prepare(double sampleRate);  // allocates
    void reset();
    void setDecay(float t60Seconds);
    void setTone(float tone);         // 0 dark .. 1 bright

    // Writes the wet signal only.
    void process(const float* inL, const float* inR, float* outL, float* outR, int numSamples);

private:
    void updateCoefficients();

    double sampleRate_ = 48000.0;
    float t60_ = 3.0f, tone_ = 0.35f;
    std::array<std::vector<float>, kLines> lines_;
    std::array<int, kLines> length_{}, pos_{};
    std::array<float, kLines> gain_{}, lp_{};
    float lpCoef_ = 0, inputGain_ = 1;
    std::vector<float> predelayL_, predelayR_;
    int predelayPos_ = 0;
};

} // namespace resonant
