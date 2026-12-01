#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

#include <juce_core/juce_core.h>

#include "DSP/LayerSnapshot.h"

// R19 / 0.6.0 (docs/SHAPER_HALFTIME.md): the SHAPER page of HamloRevolution. A serial chain after the sequencer:
//   HALF-TIME -> TAPE -> STUTTER -> FILTER -> CRUSH -> VOLUME -> PAN -> WIDTH, then the SHAPER mix and output.
// HALF-TIME plays every cycle (1/4 .. 2 bars, on the host's bar grid) at 1/2, 1/4 or 1/8 speed from its own start
// (or the previous cycle twice at 2X). The other seven modules each follow a drawn 64-point shape that repeats every
// RATE (1/16 .. 4 bars), synced to the host. Every new control is off by default; when nothing is on the chain is not
// run, so old projects and the 225 old programs are bit-exact. Zero latency (every head reads audio already heard).
// Decisions depend on the absolute sample count and the musical position only: the output does not depend on the
// host's block size. No allocation on the audio thread (prepare() sizes the histories).
namespace hpeq::shaper
{
constexpr int kPoints = 64;
enum Module { Volume, Filter, Pan, Width, Crush, Stutter, Tape, kModules };
using Shape = std::array<float, kPoints>;
using Shapes = std::array<Shape, kModules>;

const char* moduleName(int module);       // "VOLUME" ...
const char* moduleKey(int module);        // "Vol" ... (parameter ids: "shVolOn", "shVolRate" ...)
enum Curve { CurveStep, CurveLinear, CurveSmooth, kCurves };
constexpr int kRates = 9;                 // 1/16, 1/8, 1/4, 1/2, 1 Bar, 2 Bars, 4 Bars, 1/8T, 1/4T
double rateQ(int rate) noexcept;          // in quarter notes
const char* rateName(int rate);
constexpr int kSlices = 5;                // STUTTER's repeat: 1/4, 1/8, 1/16, 1/32, 1/64
double sliceQ(int slice) noexcept;
enum FilterType { LowPassFilter, HighPassFilter, BandPassFilter, kFilterTypes };
// HALF-TIME
constexpr int kSpeeds = 4;                // 1/2, 1/4, 1/8, 2X
double speedRate(int speed) noexcept;     // 0.5, 0.25, 0.125, 2
constexpr int kLengths = 4;               // 1/4, 1/2, 1 Bar, 2 Bars (the cycle)
double lengthQ(int length) noexcept;
enum HalfMode { HalfTape, HalfKeepPitch, kHalfModes };

// Shape makers (the page's buttons; the presets). `steps` = cells of a gate / random / steps shape.
enum Maker { MakeFlat, MakeSine, MakeTriangle, MakeSawUp, MakeSawDown, MakeSquare, MakePump, MakeGate, MakeRandom, MakeRampUp,
             MakeRampDown, MakeHalfStop, kMakers };
const char* makerName(int maker);
Shape make(int maker, int steps = 8, std::uint32_t seed = 1, float duty = 0.5f);
// A rhythm: '1' = full, '0' = closed, '5' = half, '.' same as '0'; each character is one cell of kPoints / length.
Shape fromPattern(const char* cells, float duty = 1.0f);
Shape inverted(const Shape&);
Shape defaultShape(int module);
float valueAt(const Shape&, double phase, int curve) noexcept; // phase 0..1

juce::String toText(const Shape&);        // 128 hex digits, 0..255 per point
bool fromText(const juce::String&, Shape&);

// Everything the chain reads, gathered once per block.
struct Settings
{
    // HALF-TIME
    bool halfOn = false;
    int speed = 0, length = 2, halfMode = HalfTape;
    double smooth = 0.15, tape = 0.0, halfMix = 1.0;
    // modules
    std::array<bool, kModules> on {};
    std::array<int, kModules> rate { 2, 4, 4, 4, 4, 4, 6 }, curve { 1, 2, 2, 2, 1, 0, 2 };
    std::array<double, kModules> depth { 1, 1, 1, 1, 1, 1, 1 };
    int filterType = LowPassFilter;
    double filterLow = 200.0, filterHigh = 8000.0, filterRes = 0.3;
    double crushDrive = 0.3;
    int slice = 2;
    double stutterDecay = 0.0;
    double mix = 1.0, outputDb = 0.0;
    Shapes shapes {};
    bool anyOn() const noexcept;
};
} // namespace hpeq::shaper

namespace hpeq::dsp
{
class RevolutionShaper
{
public:
    static constexpr double kHalfHistorySeconds = 13.0; // 2 bars at 2X need 1.5 cycles: 3 bars at 55 BPM
    static constexpr double kHistorySeconds = 5.0;      // TAPE's lag and STUTTER's slice (1/4 at 48 BPM)

    void prepare(double sampleRate);
    void reset() noexcept;
    // x: the chain's audio, in place. The transport is the one of x's first sample.
    void process(float* const* x, int numChannels, int numSamples, const shaper::Settings&, const Transport&) noexcept;

    // UI: the phase (0..1) of each module's shape and of the HALF-TIME cycle at the last processed sample
    double phase(int module) const noexcept { return shownPhase[static_cast<size_t>(module)].load(std::memory_order_relaxed); }
    double halfPhase() const noexcept { return shownHalf.load(std::memory_order_relaxed); }
    // tests
    long long samplesProcessed() const noexcept { return count; }

private:
    struct Ring
    {
        std::vector<float> data[2];
        int size = 0, head = -1;
        long long written = 0;
        void allocate(int samples);
        void clear() noexcept { head = -1; written = 0; }
        void push(float l, float r) noexcept;
        double maxAge() const noexcept { return static_cast<double>(std::min<long long>(written, size - 4) - 1); }
        float at(int ch, double age) const noexcept; // age 0 = the newest sample; cubic between samples
    };
    struct Svf
    {
        std::array<double, 2> ic1 {}, ic2 {};
    };

    void halfTime(float& l, float& r, int numChannels, double q, double spq, const shaper::Settings&) noexcept;
    void tapeStage(float& l, float& r, double v, double phase, const shaper::Settings&) noexcept;
    void stutterStage(float& l, float& r, double v, double spq, const shaper::Settings&) noexcept;

    double sampleRate = 48000.0;
    Ring halfRing, tapeRing;
    long long count = 0;     // absolute samples since reset
    // the clock: q(count) = anchorQ + (count - anchorCount) dq; re-anchored on a tempo change or a host jump only
    bool anchored = false;
    double anchorQ = 0.0, dq = 0.0, bpm = 120.0;
    long long anchorCount = 0;

    // smoothed module values
    std::array<double, shaper::kModules> smoothed {};
    bool smoothedValid = false;
    double smoothCoef = 0.0; // the slew limit per sample

    // HALF-TIME
    long long halfSegment = -1;
    double halfLastAge = 0.0, halfOldAge = 0.0, halfOldRate = 1.0;
    int halfFade = 0, halfFadeLength = 1;
    std::array<double, 2> grainAge {};
    double tapeLp[2] {}, wowPhase = 0.0;

    // TAPE (speed)
    double lag = 0.0, oldLag = 0.0, lastSpeed = 1.0, lastTapePhase = 0.0;
    int tapeFade = 0, tapeFadeLength = 1;

    // STUTTER: the slice is recorded while it plays the first time (plus the fade's length after it, heard at the
    // start of the second pass), then repeated from this buffer; releasing crossfades back to the input
    std::array<std::vector<float>, 2> loop;
    int loopCapacity = 0;
    bool stutterActive = false, stutterReleasing = false;
    long long loopStart = 0, slice = 1;
    int stutterFade = 1, releasePos = 0;
    double lastStutterValue = 0.0;
    float stutterSample(int ch, long long since, double decay, float input) noexcept;

    // FILTER
    Svf svf;
    double g = 0.0, k = 1.0;
    // CRUSH
    double crushPhase = 1.0;
    std::array<float, 2> crushHeld {};

    std::array<std::atomic<double>, shaper::kModules> shownPhase {};
    std::atomic<double> shownHalf { 0.0 };
};
} // namespace hpeq::dsp
