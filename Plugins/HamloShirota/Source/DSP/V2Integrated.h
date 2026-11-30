#pragma once
#include "DSP/V2Spatial.h"
#include "DSP/V2Motion.h"
#include "DSP/V2Settings.h"
#include "DSP/DelayLine.h"
#include "DSP/Ramp.h"
#include <array>
#include <cmath>
#include <vector>
namespace hpeq::dsp
{
const char* s4SourceIdentity() noexcept;
class V2Integrated
{
public:
    void prepare(double fs,int block);
    void targets(const v2::Controls&,bool on) noexcept;
    void process(float* l,float* r,int samples,double bpm) noexcept;
    void clearHistory() noexcept {spatial.clearHistory();motion.clearHistory();dryDelay.reset();mix.reset(mix.targetValue());gain.reset(gain.targetValue());mono.reset(mono.targetValue());clearCeiling();started=false;}
    double guardDb() const noexcept {return spatial.guardDb();}
    double azimuth() const noexcept {return motion.position().azimuth;}
    // owner 2026-11-30: wide presets must never push the output over the threshold. The output passes a
    // -0.3 dBFS peak ceiling without look-ahead (instant gain drop, 60 ms release); below it, untouched.
    double ceilingDb() const noexcept {return ceilingReduction;}
private:
    void clearCeiling() noexcept {ceilingGain=1;ceilingReduction=0;}
    double release=0,ceilingGain=1,ceilingReduction=0;
    hamlo::shirota::v2::SpatialProcessor spatial;
    hamlo::shirota::v2::MotionProcessor motion;
    hamlo::shirota::v2::MotionPath previousPath;
    v2::Controls previous{};
    bool started=false,hasPath=false;
    int steps=1;
    LinearRamp mix,gain,mono;
    AlignmentDelay dryDelay;
    std::array<std::vector<float>,2> dry;
};
}
