#include "DSP/RevolutionShaper.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace hpeq::shaper
{
namespace
{
constexpr double kPi = 3.14159265358979323846;
}

const char* moduleName(int m)
{
    static constexpr const char* names[kModules] { "VOLUME", "FILTER", "PAN", "WIDTH", "CRUSH", "STUTTER", "TAPE" };
    return names[std::clamp(m, 0, kModules - 1)];
}

const char* moduleKey(int m)
{
    static constexpr const char* keys[kModules] { "Vol", "Flt", "Pan", "Wid", "Cru", "Stu", "Tap" };
    return keys[std::clamp(m, 0, kModules - 1)];
}

double rateQ(int rate) noexcept
{
    static constexpr double q[kRates] { 0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0, 1.0 / 3.0, 2.0 / 3.0 };
    return q[std::clamp(rate, 0, kRates - 1)];
}

const char* rateName(int rate)
{
    static constexpr const char* n[kRates] { "1/16", "1/8", "1/4", "1/2", "1 BAR", "2 BARS", "4 BARS", "1/8T", "1/4T" };
    return n[std::clamp(rate, 0, kRates - 1)];
}

double sliceQ(int slice) noexcept
{
    static constexpr double q[kSlices] { 1.0, 0.5, 0.25, 0.125, 0.0625 };
    return q[std::clamp(slice, 0, kSlices - 1)];
}

double speedRate(int speed) noexcept
{
    static constexpr double r[kSpeeds] { 0.5, 0.25, 0.125, 2.0 };
    return r[std::clamp(speed, 0, kSpeeds - 1)];
}

double lengthQ(int length) noexcept
{
    static constexpr double q[kLengths] { 1.0, 2.0, 4.0, 8.0 };
    return q[std::clamp(length, 0, kLengths - 1)];
}

const char* makerName(int maker)
{
    static constexpr const char* n[kMakers] { "FLAT", "SINE", "TRIANGLE", "SAW UP", "SAW DOWN", "SQUARE", "PUMP", "GATE", "RANDOM",
                                              "RAMP UP", "RAMP DOWN", "STOP" };
    return n[std::clamp(maker, 0, kMakers - 1)];
}

Shape make(int maker, int steps, std::uint32_t seed, float duty)
{
    Shape s {};
    steps = std::clamp(steps, 1, kPoints);
    for (int i = 0; i < kPoints; ++i)
    {
        const double u = static_cast<double>(i) / kPoints;
        double v = 1.0;
        switch (maker)
        {
            case MakeFlat: v = 1.0; break;
            case MakeSine: v = 0.5 - 0.5 * std::cos(2.0 * kPi * u); break; // starts low, peaks mid-cycle
            case MakeTriangle: v = u < 0.5 ? 2.0 * u : 2.0 - 2.0 * u; break;
            case MakeSawUp: v = u; break;
            case MakeSawDown: v = 1.0 - u; break;
            case MakeSquare: v = u < 0.5 ? 1.0 : 0.0; break;
            case MakePump: // a sidechain duck: closed at the beat, back by 60 % of it, a soft knee
            {
                const double x = std::min(1.0, u / 0.6);
                v = 1.0 - std::pow(1.0 - x, 2.2);
                break;
            }
            case MakeGate:
            {
                const double cell = u * steps;
                v = cell - std::floor(cell) < static_cast<double>(duty) ? 1.0 : 0.0;
                break;
            }
            case MakeRandom:
            {
                const int cell = static_cast<int>(u * steps);
                std::uint64_t z = (static_cast<std::uint64_t>(seed) << 20) ^ static_cast<std::uint64_t>(cell * 0x9E3779B9u);
                z += 0x9E3779B97F4A7C15ull;
                z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
                z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
                z ^= z >> 31;
                v = static_cast<double>(z >> 11) * (1.0 / 9007199254740992.0);
                break;
            }
            case MakeRampUp: v = u * u; break;
            case MakeRampDown: v = 1.0 - u * u; break;
            case MakeHalfStop: // full speed, then a falling curve over the last quarter (a tape stop at the end)
                v = u < 0.75 ? 1.0 : std::pow(1.0 - (u - 0.75) / 0.25, 1.6);
                break;
            default: break;
        }
        s[static_cast<size_t>(i)] = static_cast<float>(std::clamp(v, 0.0, 1.0));
    }
    return s;
}

Shape fromPattern(const char* cells, float duty)
{
    Shape s {};
    const int n = std::max(1, static_cast<int>(std::strlen(cells)));
    for (int i = 0; i < kPoints; ++i)
    {
        const double cell = static_cast<double>(i) * n / kPoints;
        const int c = std::min(n - 1, static_cast<int>(cell));
        const char ch = cells[c];
        float v = ch == '1' ? 1.0f : ch >= '2' && ch <= '9' ? static_cast<float>(ch - '0') / 10.0f : 0.0f;
        if (cell - c >= duty)
            v = 0.0f;
        s[static_cast<size_t>(i)] = v;
    }
    return s;
}

Shape inverted(const Shape& s)
{
    Shape r {};
    for (int i = 0; i < kPoints; ++i)
        r[static_cast<size_t>(i)] = 1.0f - s[static_cast<size_t>(i)];
    return r;
}

Shape defaultShape(int module)
{
    switch (module)
    {
        case Volume: return make(MakePump);
        case Filter: return make(MakeSine);
        case Pan: return make(MakeSine);
        case Width: return make(MakeTriangle);
        case Crush: return make(MakeSawUp);
        case Stutter: return fromPattern("0000000000001111");
        case Tape: return make(MakeHalfStop);
        default: return make(MakeFlat);
    }
}

float valueAt(const Shape& s, double phase, int curve) noexcept
{
    phase -= std::floor(phase);
    const double pos = phase * kPoints;
    const int i = std::min(kPoints - 1, static_cast<int>(pos));
    const double f = pos - i;
    const float a = s[static_cast<size_t>(i)], b = s[static_cast<size_t>((i + 1) % kPoints)];
    switch (curve)
    {
        case CurveStep: return a;
        case CurveSmooth:
        {
            const double w = 0.5 - 0.5 * std::cos(kPi * f);
            return static_cast<float>(a + (b - a) * w);
        }
        default: return static_cast<float>(a + (b - a) * f);
    }
}

juce::String toText(const Shape& s)
{
    juce::String t;
    t.preallocateBytes(2 * kPoints + 1);
    for (auto v : s)
        t << juce::String::toHexString(juce::jlimit(0, 255, juce::roundToInt(v * 255.0f))).paddedLeft('0', 2);
    return t;
}

bool fromText(const juce::String& text, Shape& s)
{
    if (text.length() != 2 * kPoints || !text.containsOnly("0123456789abcdefABCDEF"))
        return false;
    for (int i = 0; i < kPoints; ++i)
        s[static_cast<size_t>(i)] = static_cast<float>(text.substring(2 * i, 2 * i + 2).getHexValue32()) / 255.0f;
    return true;
}

bool Settings::anyOn() const noexcept
{
    if (halfOn)
        return true;
    for (bool b : on)
        if (b)
            return true;
    return false;
}
} // namespace hpeq::shaper

namespace hpeq::dsp
{
namespace
{
constexpr double kPi = 3.14159265358979323846;
}
using namespace hpeq::shaper;

void RevolutionShaper::Ring::allocate(int samples)
{
    size = std::max(16, samples);
    for (auto& d : data)
        d.assign(static_cast<size_t>(size), 0.0f);
    clear();
}

void RevolutionShaper::Ring::push(float l, float r) noexcept
{
    head = head + 1 >= size ? 0 : head + 1;
    data[0][static_cast<size_t>(head)] = l;
    data[1][static_cast<size_t>(head)] = r;
    ++written;
}

float RevolutionShaper::Ring::at(int ch, double age) const noexcept
{
    if (written <= 0)
        return 0.0f;
    age = std::clamp(age, 0.0, std::max(0.0, maxAge()));
    const auto whole = static_cast<long long>(age);
    const double f = age - static_cast<double>(whole);
    const auto& d = data[static_cast<size_t>(ch)];
    const auto sample = [&](long long a)
    {
        a = std::clamp<long long>(a, 0, std::min<long long>(written, size) - 1);
        long long i = head - a;
        if (i < 0)
            i += size;
        return static_cast<double>(d[static_cast<size_t>(i)]);
    };
    if (f == 0.0)
        return static_cast<float>(sample(whole));
    // 4-point Hermite between age whole (newer) and whole + 1 (older)
    const double y0 = sample(whole - 1), y1 = sample(whole), y2 = sample(whole + 1), y3 = sample(whole + 2);
    const double c1 = 0.5 * (y2 - y0), c2 = y0 - 2.5 * y1 + 2.0 * y2 - 0.5 * y3, c3 = 0.5 * (y3 - y0) + 1.5 * (y1 - y2);
    return static_cast<float>(((c3 * f + c2) * f + c1) * f + y1);
}

void RevolutionShaper::prepare(double fs)
{
    sampleRate = fs > 0.0 ? fs : 48000.0;
    halfRing.allocate(static_cast<int>(std::ceil(kHalfHistorySeconds * sampleRate)));
    tapeRing.allocate(static_cast<int>(std::ceil(kHistorySeconds * sampleRate)));
    loopCapacity = static_cast<int>(std::ceil(2.2 * sampleRate)); // a 1/4 slice down to 28 BPM, plus the fade
    for (auto& l : loop)
        l.assign(static_cast<size_t>(loopCapacity), 0.0f);
    smoothCoef = 1.0 / (0.0015 * sampleRate);
    reset();
}

void RevolutionShaper::reset() noexcept
{
    halfRing.clear();
    tapeRing.clear();
    count = 0;
    anchored = false;
    smoothedValid = false;
    halfSegment = -1;
    halfLastAge = halfOldAge = 0.0;
    halfOldRate = 1.0;
    halfFade = halfFadeLength = 1;
    grainAge = {};
    tapeLp[0] = tapeLp[1] = 0.0;
    wowPhase = 0.0;
    lag = oldLag = 0.0;
    lastSpeed = 1.0;
    lastTapePhase = 0.0;
    tapeFade = tapeFadeLength = 1;
    stutterActive = stutterReleasing = false;
    loopStart = 0;
    slice = 1;
    stutterFade = 1;
    releasePos = 0;
    lastStutterValue = 0.0;
    svf = {};
    crushPhase = 1.0e9;
    crushHeld = {};
    for (auto& p : shownPhase)
        p.store(0.0, std::memory_order_relaxed);
    shownHalf.store(0.0, std::memory_order_relaxed);
}

void RevolutionShaper::halfTime(float& l, float& r, int numChannels, double q, double spq, const Settings& s) noexcept
{
    const double rate = speedRate(s.speed), cycleQ = lengthQ(s.length), L = cycleQ * spq;
    const bool twoX = rate > 1.0;
    const double segQ = twoX ? 0.5 * cycleQ : cycleQ;
    const auto seg = static_cast<long long>(std::floor(q / segQ));
    const double u = (q - static_cast<double>(seg) * segQ) * spq;
    double age = 0.0;
    if (!twoX)
        age = (1.0 - rate) * u;
    else
    {
        const auto cycle = static_cast<long long>(std::floor(q / cycleQ));
        age = (seg - 2 * cycle == 1 ? 1.5 * L : L) - u; // both halves play the previous cycle at double speed
    }
    age = std::clamp(age, 0.0, std::max(0.0, halfRing.maxAge()));
    {
        const double cq = q - std::floor(q / cycleQ) * cycleQ;
        shownHalf.store(cq / cycleQ, std::memory_order_relaxed);
    }

    const float dryL = l, dryR = r;
    float wetL = 0.0f, wetR = 0.0f;
    if (s.halfMode == HalfKeepPitch)
    {
        // two Hann grains, half a grain apart; a grain reads at the age the head had when it started (pitch kept)
        const int grain = std::max(64, static_cast<int>(0.046 * sampleRate) & ~1);
        for (int v = 0; v < 2; ++v)
        {
            const long long pos = (count + static_cast<long long>(v) * (grain / 2)) % grain;
            if (pos == 0 || halfSegment < 0)
                grainAge[static_cast<size_t>(v)] = age;
            const double w = std::sin(kPi * static_cast<double>(pos) / grain);
            const double gw = w * w;
            const double a = std::min(grainAge[static_cast<size_t>(v)], halfRing.maxAge());
            wetL += static_cast<float>(gw * halfRing.at(0, a));
            if (numChannels > 1)
                wetR += static_cast<float>(gw * halfRing.at(1, a));
        }
        halfSegment = seg;
    }
    else
    {
        // TAPE: the head moves at the speed (an octave down at 1/2). A jump (a new cycle or half, a tempo or setting
        // change, a host jump) crossfades from the old head, which carries on, over SMOOTH's length.
        const double expected = halfLastAge + (1.0 - halfOldRate);
        if (halfSegment >= 0 && (seg != halfSegment || std::abs(age - expected) > 1.5))
        {
            halfOldAge = expected;
            halfFade = 0;
            halfFadeLength = std::max(16, static_cast<int>(0.001 * sampleRate + s.smooth * std::min(0.25 * L, 0.12 * sampleRate)));
        }
        double tapeAge = age;
        if (s.tape > 0.0)
        {
            wowPhase += 0.55 / sampleRate;
            wowPhase -= std::floor(wowPhase);
            tapeAge += s.tape * 0.0012 * sampleRate * (1.0 + std::sin(2.0 * kPi * wowPhase));
        }
        wetL = halfRing.at(0, tapeAge);
        wetR = numChannels > 1 ? halfRing.at(1, tapeAge) : wetL;
        if (halfFade < halfFadeLength)
        {
            // a linear crossfade from the old head (carrying on) to the new cycle over SMOOTH's length: the two gains
            // sum to 1, so a restart never peaks above the louder of the two heads (first: the new head in 1 ms with
            // the old fading over SMOOTH; it summed two downbeats and peaked +5 dB over the input on drums at 2X)
            const double x = static_cast<double>(halfFade) / halfFadeLength;
            const double gNew = x, gOld = 1.0 - x;
            const double oa = std::clamp(halfOldAge, 0.0, std::max(0.0, halfRing.maxAge()));
            wetL = static_cast<float>(gNew * wetL + gOld * halfRing.at(0, oa));
            if (numChannels > 1)
                wetR = static_cast<float>(gNew * wetR + gOld * halfRing.at(1, oa));
            halfOldAge += 1.0 - halfOldRate;
            ++halfFade;
        }
        halfSegment = seg;
        halfLastAge = age;
        halfOldRate = rate;
    }
    if (s.tape > 0.0)
    {
        // tape colour: a gentle low pass (18 kHz -> 3.5 kHz) and a soft saturation
        const double fc = 18000.0 * std::pow(3500.0 / 18000.0, s.tape);
        const double a = 1.0 - std::exp(-2.0 * kPi * std::min(fc, 0.45 * sampleRate) / sampleRate);
        const double drive = 1.0 + 2.0 * s.tape;
        tapeLp[0] += a * (wetL - tapeLp[0]);
        tapeLp[1] += a * (wetR - tapeLp[1]);
        wetL = static_cast<float>(std::tanh(drive * tapeLp[0]) / drive);
        wetR = static_cast<float>(std::tanh(drive * tapeLp[1]) / drive);
    }
    if (numChannels < 2)
        wetR = wetL;
    l = static_cast<float>(dryL + s.halfMix * (wetL - dryL));
    r = static_cast<float>(dryR + s.halfMix * (wetR - dryR));
}

void RevolutionShaper::tapeStage(float& l, float& r, double v, double phase, const Settings& s) noexcept
{
    // TAPE: the shape is the speed (1 = normal, 0 = stopped); the head falls behind by (1 - speed) per sample and
    // comes back at the start of every cycle (crossfaded). Near a stop it fades out, as a tape that stops does.
    const double speed = 1.0 - s.depth[Tape] * (1.0 - std::clamp(v, 0.0, 1.0));
    if (phase < lastTapePhase - 0.5 && lag > 0.5)
    {
        oldLag = lag;
        lag = 0.0;
        tapeFade = 0;
        tapeFadeLength = std::max(16, static_cast<int>(0.012 * sampleRate));
    }
    lastTapePhase = phase;
    const double maxLag = std::max(0.0, tapeRing.maxAge());
    lag = std::clamp(lag + (1.0 - speed), 0.0, maxLag);
    const auto gainOf = [](double sp)
    {
        const double x = std::clamp(sp / 0.18, 0.0, 1.0);
        return x * x * (3.0 - 2.0 * x);
    };
    const double gNow = gainOf(speed);
    float yl = static_cast<float>(gNow * tapeRing.at(0, lag)), yr = static_cast<float>(gNow * tapeRing.at(1, lag));
    if (tapeFade < tapeFadeLength)
    {
        const double x = static_cast<double>(tapeFade) / tapeFadeLength;
        const double gNew = std::sin(0.5 * kPi * x), gOld = std::cos(0.5 * kPi * x) * gainOf(lastSpeed);
        oldLag = std::clamp(oldLag + (1.0 - lastSpeed), 0.0, maxLag);
        yl = static_cast<float>(gNew * yl + gOld * tapeRing.at(0, oldLag));
        yr = static_cast<float>(gNew * yr + gOld * tapeRing.at(1, oldLag));
        ++tapeFade;
    }
    else
        lastSpeed = speed;
    l = yl;
    r = yr;
}

float RevolutionShaper::stutterSample(int ch, long long since, double decay, float input) noexcept
{
    // `since` = samples since the slice started; pass 0 is the input itself (recorded), pass r >= 1 the slice again
    auto& buf = loop[static_cast<size_t>(ch)];
    const long long rep = since / slice, p = since % slice;
    if (rep == 0)
    {
        if (p < loopCapacity)
            buf[static_cast<size_t>(p)] = input;
        return input;
    }
    const double gain = std::pow(1.0 - decay, static_cast<double>(rep));
    float y = static_cast<float>(gain * buf[static_cast<size_t>(p)]);
    if (p < stutterFade)
    {
        // the start of a pass: crossfade from the previous pass carrying on past the slice's end (the audio that
        // followed the slice, heard live at the start of pass 1 and recorded behind the slice)
        float carry = 0.0f;
        if (rep == 1)
        {
            carry = input;
            if (slice + p < loopCapacity)
                buf[static_cast<size_t>(slice + p)] = input;
        }
        else
            carry = static_cast<float>(std::pow(1.0 - decay, static_cast<double>(rep - 1)) * buf[static_cast<size_t>(slice + p)]);
        const double x = static_cast<double>(p) / stutterFade;
        y = static_cast<float>(std::sin(0.5 * kPi * x) * y + std::cos(0.5 * kPi * x) * carry);
    }
    return y;
}

void RevolutionShaper::stutterStage(float& l, float& r, double v, double spq, const Settings& s) noexcept
{
    const bool want = v >= 0.5;
    if (want && !stutterActive)
    {
        stutterActive = true;
        stutterReleasing = false;
        loopStart = count;
        slice = std::clamp<long long>(static_cast<long long>(std::llround(sliceQ(s.slice) * spq)), 16, loopCapacity / 2);
        stutterFade = static_cast<int>(std::max<long long>(8, std::min<long long>(static_cast<long long>(0.003 * sampleRate), slice / 4)));
    }
    else if (!want && stutterActive)
    {
        stutterActive = false;
        stutterReleasing = count - loopStart >= slice; // pass 0 is the input already: nothing to release
        releasePos = 0;
    }
    if (!stutterActive && !stutterReleasing)
        return;
    const long long since = count - loopStart;
    const float il = l, ir = r;
    float yl = stutterSample(0, since, s.stutterDecay, il);
    float yr = stutterSample(1, since, s.stutterDecay, ir);
    if (stutterReleasing)
    {
        const double x = static_cast<double>(releasePos) / stutterFade;
        yl = static_cast<float>(std::sin(0.5 * kPi * x) * il + std::cos(0.5 * kPi * x) * yl);
        yr = static_cast<float>(std::sin(0.5 * kPi * x) * ir + std::cos(0.5 * kPi * x) * yr);
        if (++releasePos >= stutterFade)
            stutterReleasing = false;
    }
    const double d = s.depth[Stutter];
    l = static_cast<float>(il + d * (yl - il));
    r = static_cast<float>(ir + d * (yr - ir));
}

void RevolutionShaper::process(float* const* x, int numChannels, int numSamples, const Settings& s, const Transport& t) noexcept
{
    if (numSamples <= 0 || numChannels <= 0 || halfRing.size == 0)
        return;
    const double tempo = t.bpm > 1.0 && std::isfinite(t.bpm) ? std::clamp(t.bpm, 20.0, 999.0) : 120.0;
    const double newDq = tempo / (60.0 * sampleRate);
    const bool host = t.playing && t.hasPosition && std::isfinite(t.ppqAtBlockStart);
    if (!anchored)
    {
        anchorQ = host ? t.ppqAtBlockStart : 0.0;
        anchorCount = count;
        dq = newDq;
        bpm = tempo;
        anchored = true;
    }
    else
    {
        const double predicted = anchorQ + static_cast<double>(count - anchorCount) * dq;
        if (tempo != bpm)
        {
            anchorQ = predicted;
            anchorCount = count;
            dq = newDq;
            bpm = tempo;
        }
        if (host && std::abs(t.ppqAtBlockStart - (anchorQ + static_cast<double>(count - anchorCount) * dq)) > std::max(4.0 * dq, 1.0e-6))
        {
            anchorQ = t.ppqAtBlockStart; // the host moved (a loop, a locate): follow it
            anchorCount = count;
        }
    }
    const double spq = 1.0 / dq;

    const double outGain = std::pow(10.0, s.outputDb / 20.0);
    const bool stereo = numChannels > 1;
    float* L = x[0];
    float* R = stereo ? x[1] : x[0];

    for (int i = 0; i < numSamples; ++i, ++count)
    {
        // (+1e-9 quarter, 1/20000 of a sample: a grid line computed as 3.9999999 still falls on its own bar)
        const double q = anchorQ + static_cast<double>(count - anchorCount) * dq + 1.0e-9;
        float l = L[i], r = stereo ? R[i] : L[i];
        const float dryL = l, dryR = r;

        // the shapes' values at this sample
        std::array<double, kModules> raw {}, ph {};
        for (int m = 0; m < kModules; ++m)
        {
            if (!s.on[static_cast<size_t>(m)])
                continue;
            const double rq = rateQ(s.rate[static_cast<size_t>(m)]);
            ph[static_cast<size_t>(m)] = (q - std::floor(q / rq) * rq) / rq;
            raw[static_cast<size_t>(m)] = valueAt(s.shapes[static_cast<size_t>(m)], ph[static_cast<size_t>(m)], s.curve[static_cast<size_t>(m)]);
            auto& sm = smoothed[static_cast<size_t>(m)];
            // a slew limit (full scale in 1.5 ms): a step reaches its value exactly (a gate closes to silence), no click
            sm = smoothedValid ? sm + std::clamp(raw[static_cast<size_t>(m)] - sm, -smoothCoef, smoothCoef) : raw[static_cast<size_t>(m)];
        }
        smoothedValid = true;

        if (s.halfOn)
        {
            halfRing.push(l, r);
            halfTime(l, r, numChannels, q, spq, s);
        }
        if (s.on[Tape])
        {
            tapeRing.push(l, r);
            tapeStage(l, r, smoothed[Tape], ph[Tape], s);
        }
        if (s.on[Stutter])
            stutterStage(l, r, raw[Stutter], spq, s);
        else if (stutterActive || stutterReleasing)
            stutterActive = stutterReleasing = false;
        if (s.on[Filter])
        {
            const double v = std::clamp(smoothed[Filter], 0.0, 1.0);
            const double lo = std::clamp(std::min(s.filterLow, s.filterHigh), 20.0, 0.45 * sampleRate);
            const double hi = std::clamp(std::max(s.filterLow, s.filterHigh), 20.0, 0.45 * sampleRate);
            const double fc = lo * std::pow(hi / lo, v);
            g = std::tan(kPi * fc / sampleRate);
            k = 2.0 * (1.0 - 0.95 * std::clamp(s.filterRes, 0.0, 1.0));
            const double a1 = 1.0 / (1.0 + g * (g + k)), a2 = g * a1, a3 = g * a2;
            float* io[2] { &l, &r };
            for (int ch = 0; ch < (stereo ? 2 : 1); ++ch)
            {
                const double in = *io[ch];
                auto& c1 = svf.ic1[static_cast<size_t>(ch)];
                auto& c2 = svf.ic2[static_cast<size_t>(ch)];
                const double v3 = in - c2, v1 = a1 * c1 + a2 * v3, v2 = c2 + a2 * c1 + a3 * v3;
                c1 = 2.0 * v1 - c1;
                c2 = 2.0 * v2 - c2;
                const double y = s.filterType == HighPassFilter ? in - k * v1 - v2 : s.filterType == BandPassFilter ? k * v1 : v2;
                *io[ch] = static_cast<float>(in + s.depth[Filter] * (y - in));
            }
            if (!stereo)
                r = l;
        }
        if (s.on[Crush])
        {
            const double amount = std::clamp(smoothed[Crush] * s.depth[Crush], 0.0, 1.0);
            const double hold = 1.0 + 31.0 * amount * amount;
            crushPhase += 1.0;
            if (crushPhase >= hold)
            {
                crushPhase = std::fmod(crushPhase, hold);
                crushHeld = { l, r };
            }
            if (amount > 1.0e-4)
            {
                const double levels = std::pow(2.0, 15.0 - 12.5 * amount);
                const double drive = 1.0 + 8.0 * s.crushDrive * amount;
                const double wet = std::min(1.0, 4.0 * amount);
                float* io[2] { &l, &r };
                for (int ch = 0; ch < 2; ++ch)
                {
                    double y = crushHeld[static_cast<size_t>(ch)];
                    y = std::tanh(drive * y) / drive;
                    y = std::round(y * levels) / levels;
                    *io[ch] = static_cast<float>(*io[ch] + wet * (y - *io[ch]));
                }
            }
        }
        if (s.on[Volume])
        {
            const double gain = 1.0 - s.depth[Volume] * (1.0 - std::clamp(smoothed[Volume], 0.0, 1.0));
            l = static_cast<float>(l * gain);
            r = static_cast<float>(r * gain);
        }
        if (stereo && s.on[Pan])
        {
            // a balance that never boosts: the side panned towards stays at unity, the other follows a cosine
            // (first: constant-power with a sqrt 2 boost; +2.7 dB peaks on stereo material)
            const double p = std::clamp(s.depth[Pan] * (2.0 * smoothed[Pan] - 1.0), -1.0, 1.0);
            l = static_cast<float>(l * (p > 0.0 ? std::cos(0.5 * kPi * p) : 1.0));
            r = static_cast<float>(r * (p < 0.0 ? std::cos(-0.5 * kPi * p) : 1.0));
        }
        if (stereo && s.on[Width])
        {
            const double w = std::clamp(1.0 + s.depth[Width] * (2.0 * smoothed[Width] - 1.0), 0.0, 2.0);
            const double mid = 0.5 * (l + r), side = 0.5 * (l - r) * w;
            l = static_cast<float>(mid + side);
            r = static_cast<float>(mid - side);
        }

        l = static_cast<float>((dryL + s.mix * (l - dryL)) * outGain);
        r = static_cast<float>((dryR + s.mix * (r - dryR)) * outGain);
        if (!std::isfinite(l)) l = 0.0f;
        if (!std::isfinite(r)) r = 0.0f;
        L[i] = l;
        if (stereo)
            R[i] = r;
        if (i == numSamples - 1)
            for (int m = 0; m < kModules; ++m)
                shownPhase[static_cast<size_t>(m)].store(s.on[static_cast<size_t>(m)] ? ph[static_cast<size_t>(m)] : (q - std::floor(q / rateQ(s.rate[static_cast<size_t>(m)])) * rateQ(s.rate[static_cast<size_t>(m)])) / rateQ(s.rate[static_cast<size_t>(m)]), std::memory_order_relaxed);
    }
}
} // namespace hpeq::dsp
