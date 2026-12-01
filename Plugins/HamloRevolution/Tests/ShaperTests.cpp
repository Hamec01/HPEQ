// R19 (docs/SHAPER_HALFTIME.md): HALF-TIME and the SHAPER modules - timing on the host's tempo, gate shapes, the stutter
// slice, no clicks / NaNs, block independence, state, the old output when everything is off, and every SHAPER preset
// doing what its name says (measured, logged for the report).

#include <cmath>
#include <map>
#include <memory>

#include <juce_audio_processors/juce_audio_processors.h>

#include "DSP/RevolutionShaper.h"
#include "Standalone/ModulePluginEditor.h"
#include "Standalone/ModulePluginProcessor.h"
#include "TestSignals.h"

namespace hamlo::test
{
using hpeq::standalone::ModuleKind;
using hpeq::standalone::ModulePluginProcessor;
namespace sh = hpeq::shaper;

namespace
{
constexpr int kBeat = 24000; // 120 BPM at 48 kHz
constexpr int kBar = 4 * kBeat;

juce::AudioBuffer<float> impulsesOnBeats(int samples, int beat = kBeat)
{
    juce::AudioBuffer<float> x(2, samples);
    x.clear();
    for (int i = 0; i < samples; i += beat)
        for (int ch = 0; ch < 2; ++ch)
            x.setSample(ch, i, 1.0f);
    return x;
}

juce::AudioBuffer<float> noise(double seconds, int seed = 3, double gain = 0.3)
{
    const int n = static_cast<int>(seconds * kFs);
    juce::AudioBuffer<float> x(2, n);
    juce::Random rng(seed);
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 0; i < n; ++i)
            x.setSample(ch, i, static_cast<float>(gain * (2.0 * rng.nextDouble() - 1.0)));
    return x;
}

// the chain alone, blocks of `block`, an optional host transport (playing from ppq0)
juce::AudioBuffer<float> runShaper(const sh::Settings& s, const juce::AudioBuffer<float>& x, int block = 512, double bpm = 120.0,
                                   bool hostPlaying = false, double ppq0 = 0.0)
{
    hpeq::dsp::RevolutionShaper chain;
    chain.prepare(kFs);
    auto y = x;
    float* ptr[2] {};
    for (int start = 0; start < y.getNumSamples(); start += block)
    {
        const int n = juce::jmin(block, y.getNumSamples() - start);
        ptr[0] = y.getWritePointer(0, start);
        ptr[1] = y.getWritePointer(1, start);
        hpeq::dsp::Transport t;
        t.bpm = bpm;
        t.playing = hostPlaying;
        t.hasPosition = hostPlaying;
        t.ppqAtBlockStart = ppq0 + start * bpm / (60.0 * kFs);
        chain.process(ptr, 2, n, s, t);
    }
    return y;
}

juce::AudioBuffer<float> renderPlugin(ModulePluginProcessor& p, const juce::AudioBuffer<float>& x, int block = 512, int prepared = -1)
{
    p.prepareToPlay(kFs, prepared > 0 ? prepared : block);
    auto y = x;
    juce::MidiBuffer midi;
    for (int start = 0; start < y.getNumSamples(); start += block)
    {
        juce::AudioBuffer<float> view(y.getArrayOfWritePointers(), 2, start, juce::jmin(block, y.getNumSamples() - start));
        p.processBlock(view, midi);
    }
    return y;
}

double peakIn(const juce::AudioBuffer<float>& y, int from, int to, int ch = 0)
{
    double m = 0.0;
    for (int i = juce::jmax(0, from); i < juce::jmin(to, y.getNumSamples()); ++i)
        m = std::max(m, static_cast<double>(std::abs(y.getSample(ch, i))));
    return m;
}

double rmsIn(const juce::AudioBuffer<float>& y, int from, int to, int ch = -1)
{
    double s = 0.0;
    int n = 0;
    for (int c = 0; c < 2; ++c)
    {
        if (ch >= 0 && c != ch)
            continue;
        for (int i = juce::jmax(0, from); i < juce::jmin(to, y.getNumSamples()); ++i, ++n)
            s += static_cast<double>(y.getSample(c, i)) * y.getSample(c, i);
    }
    return 10.0 * std::log10(s / std::max(1, n) + 1.0e-20);
}

double maxStep(const juce::AudioBuffer<float>& y)
{
    double m = 0.0;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 1; i < y.getNumSamples(); ++i)
            m = std::max(m, static_cast<double>(std::abs(y.getSample(ch, i) - y.getSample(ch, i - 1))));
    return m;
}

bool allFinite(const juce::AudioBuffer<float>& y)
{
    for (int ch = 0; ch < y.getNumChannels(); ++ch)
        for (int i = 0; i < y.getNumSamples(); ++i)
            if (!std::isfinite(y.getSample(ch, i)))
                return false;
    return true;
}

// zero crossings per second of channel 0 in [from, to)
double crossingRate(const juce::AudioBuffer<float>& y, int from, int to)
{
    int c = 0;
    for (int i = from + 1; i < to; ++i)
        if ((y.getSample(0, i - 1) < 0.0f) != (y.getSample(0, i) < 0.0f))
            ++c;
    return c * kFs / (to - from) / 2.0;
}

sh::Settings halfSettings(int speed, int length, int mode)
{
    sh::Settings s;
    s.halfOn = true;
    s.speed = speed;
    s.length = length;
    s.halfMode = mode;
    s.smooth = 0.0;
    return s;
}

sh::Settings moduleSettings(int m, const sh::Shape& shape, int rate, int curve, double depth = 1.0)
{
    sh::Settings s;
    s.on[static_cast<size_t>(m)] = true;
    s.rate[static_cast<size_t>(m)] = rate;
    s.curve[static_cast<size_t>(m)] = curve;
    s.depth[static_cast<size_t>(m)] = depth;
    s.shapes[static_cast<size_t>(m)] = shape;
    return s;
}
} // namespace

class ShaperTests final : public juce::UnitTest
{
public:
    ShaperTests() : juce::UnitTest("Shaper R19", "HamloRevolution") {}

    void runTest() override
    {
        beginTest("Off: new parameters at their defaults or moved while off leave the old output bit-exact");
        {
            const auto loop = drums(2.0);
            auto a = std::make_unique<ModulePluginProcessor>(ModuleKind::Revolution);
            const auto ref = renderPlugin(*a, loop);
            auto b = std::make_unique<ModulePluginProcessor>(ModuleKind::Revolution);
            for (const char* id : { "halfSpeed", "halfLength", "halfMode", "shpVolRate", "shpFltLow", "shpMix", "shpOutput", "shpStuSlice" })
                b->setParameterValue(id, 1);
            b->setShape(sh::Volume, sh::make(sh::MakeSquare));
            expect(bitExact(renderPlugin(*b, loop), ref));
            for (const auto& spec : b->getSpec().parameters)
                if (hpeq::standalone::isAppendedR19(spec.id) && (spec.id.endsWith("On")))
                    expectEquals(b->parameterValue(spec.id), 0.0, spec.id);
        }

        beginTest("Half-time timing at the host tempo: 1/2 of a 1-bar cycle puts beat 2 on beat 3 (120 and 90 BPM)");
        for (const double bpm : { 120.0, 90.0 })
        {
            const int beat = static_cast<int>(std::lround(60.0 / bpm * kFs)), bar = 4 * beat;
            const auto x = impulsesOnBeats(4 * bar, beat);
            const auto y = runShaper(halfSettings(0, 2, sh::HalfTape), x, 512, bpm);
            for (int cycle = 1; cycle < 4; ++cycle)
            {
                const int c = cycle * bar;
                expect(peakIn(y, c + 2 * beat - 3, c + 2 * beat + 3) > 0.4, "beat 2 of the source at beat 3, bpm " + juce::String(bpm));
                expect(peakIn(y, c + beat - 200, c + beat + 200) < 0.02, "nothing on beat 2");
                expect(peakIn(y, c + 3 * beat - 200, c + 3 * beat + 200) < 0.02, "nothing on beat 4");
            }
        }

        beginTest("Half-time follows the host's bar: playing from ppq 6 (the middle of bar 2), the cycle restarts at ppq 8");
        {
            // the input's beats sit on the host's beats; from ppq 6 the first block is the second half of a bar
            const auto x = impulsesOnBeats(3 * kBar);
            const auto y = runShaper(halfSettings(0, 2, sh::HalfTape), x, 480, 120.0, true, 6.0);
            // host bar 3 starts at ppq 8 = sample 2 beats; its beat 2 (sample 3 beats) is heard at its beat 3 (sample 4 beats)
            expect(peakIn(y, 4 * kBeat - 3, 4 * kBeat + 3) > 0.4);
            expect(peakIn(y, 3 * kBeat - 200, 3 * kBeat + 200) < 0.02);
            expect(peakIn(y, 2 * kBeat - 3, 2 * kBeat + 3) > 0.4); // the bar's downbeat is heard on it
        }

        beginTest("Quarter time and double time");
        {
            const auto x = impulsesOnBeats(6 * kBar);
            const auto q = runShaper(halfSettings(1, 3, sh::HalfTape), x); // 2-bar cycle at 1/4: beat 1 -> 0, beat 2 -> 4 beats
            expect(peakIn(q, 2 * kBar + kBar - 3, 2 * kBar + kBar + 3) > 0.25, "source beat 2 at beat 5");
            expect(peakIn(q, 2 * kBar + kBeat - 200, 2 * kBar + kBeat + 200) < 0.02 && peakIn(q, 2 * kBar + 2 * kBeat - 200, 2 * kBar + 2 * kBeat + 200) < 0.02);
            const auto d = runShaper(halfSettings(3, 2, sh::HalfTape), x); // 2X: the previous bar's beats every 1/8
            int hits = 0;
            for (int k = 0; k < 8; ++k)
                hits += peakIn(d, 2 * kBar + k * kBeat / 2 - 2, 2 * kBar + k * kBeat / 2 + 2) > 0.4 ? 1 : 0;
            expectEquals(hits, 8);
            expect(peakIn(d, 2 * kBar + kBeat / 4 - 200, 2 * kBar + kBeat / 4 + 200) < 0.02);
        }

        beginTest("Tape lowers the pitch an octave; KEEP PITCH keeps it");
        {
            const auto x = sine(4.0, 1000.0, -12.0);
            const auto tape = runShaper(halfSettings(0, 2, sh::HalfTape), x);
            const auto keep = runShaper(halfSettings(0, 2, sh::HalfKeepPitch), x);
            const double ft = crossingRate(tape, kBar + 4800, kBar + 4800 + 48000), fk = crossingRate(keep, kBar + 4800, kBar + 4800 + 48000);
            logMessage("  tape " + juce::String(ft, 1) + " Hz, keep pitch " + juce::String(fk, 1) + " Hz");
            expectWithinAbsoluteError(ft, 500.0, 5.0);
            expectWithinAbsoluteError(fk, 1000.0, 10.0);
        }

        beginTest("Gate shapes: a 1/16 gate closes the sound to silence and opens it at full level");
        {
            const auto x = sine(4.5, 300.0, -6.0); // bar 2 is measured (bar 1 starts the smoothing)
            const auto y = runShaper(moduleSettings(sh::Volume, sh::make(sh::MakeGate, 16, 1, 0.5f), 4, sh::CurveStep), x);
            const int sixteenth = kBeat / 4, edge = 200; // 4 ms clear of the 1.2 ms smoothing
            double worstClosed = -400.0, worstOpen = 0.0;
            for (int k = 0; k < 16; ++k)
            {
                const int a = kBar + k * sixteenth;
                worstOpen = std::min(worstOpen, rmsIn(y, a + edge, a + sixteenth / 2 - edge) - rmsIn(x, a + edge, a + sixteenth / 2 - edge));
                worstClosed = std::max(worstClosed, rmsIn(y, a + sixteenth / 2 + edge, a + sixteenth - edge) - rmsIn(x, a + edge, a + sixteenth / 2 - edge));
            }
            logMessage("  open " + juce::String(worstOpen, 3) + " dB, closed " + juce::String(worstClosed, 1) + " dB");
            expect(worstOpen > -0.05 && worstClosed < -80.0);
            // a pump of depth 0.9: -20 dB at the beat, back near unity at the end of the beat
            const auto p = runShaper(moduleSettings(sh::Volume, sh::make(sh::MakePump), 2, sh::CurveSmooth, 0.9), x);
            const double atBeat = rmsIn(p, kBar + 60, kBar + 400) - rmsIn(x, kBar + 60, kBar + 400);
            const double late = rmsIn(p, kBar + kBeat - 3000, kBar + kBeat - 200) - rmsIn(x, kBar + kBeat - 3000, kBar + kBeat - 200);
            logMessage("  pump: " + juce::String(atBeat, 1) + " dB at the beat, " + juce::String(late, 2) + " dB late");
            expect(atBeat < -14.0 && late > -0.5);
        }

        beginTest("Stutter: the slice repeats with its exact length (1/16 = 6000 samples, 1/64 = 1500 at 120 BPM)");
        {
            const auto x = noise(3.0);
            const auto y = runShaper(moduleSettings(sh::Stutter, sh::fromPattern("1111000000000000"), 4, sh::CurveStep), x);
            constexpr int slice = 6000, fade = 144; // 3 ms
            const int a = kBar;                     // the shape rises at the bar line
            expect(bitExact(segment(y, a, slice), segment(x, a, slice)), "pass 0 is the input");
            double worst = 0.0;
            for (int r = 2; r < 4; ++r)
                for (int i = 0; i < slice; ++i)
                    if (i >= fade)
                        worst = std::max(worst, static_cast<double>(std::abs(y.getSample(0, a + r * slice + i) - x.getSample(0, a + i))));
            expect(worst < 1.0e-6, "repeats equal the slice: " + juce::String(worst));
            // after the active quarter the input is back (beyond the release fade)
            const int end = a + kBeat + fade + 10;
            expect(differenceDb(segment(y, end, 4000), segment(x, end, 4000)) < -200.0);
            // 1/64 slices
            auto s64 = moduleSettings(sh::Stutter, sh::fromPattern("1111000000000000"), 4, sh::CurveStep);
            s64.slice = 4;
            const auto z = runShaper(s64, x);
            constexpr int small = 1500, smallFade = 144;
            double w2 = 0.0;
            for (int r = 2; r < 16; ++r)
                for (int i = smallFade; i < small; ++i)
                    w2 = std::max(w2, static_cast<double>(std::abs(z.getSample(1, a + r * small + i) - x.getSample(1, a + i))));
            expect(w2 < 1.0e-6);
        }

        beginTest("No clicks or NaNs: every module and half-time with hard shapes on a sine, blocks 1 .. 4096 identical");
        {
            const auto x = sine(3.0, 220.0, -6.0);
            const double base = maxStep(x);
            juce::Random rng(11);
            for (int m = -1; m < sh::kModules; ++m)
            {
                sh::Settings s;
                if (m < 0)
                {
                    s = halfSettings(0, 2, sh::HalfTape);
                    s.smooth = 0.3;
                }
                else
                    s = moduleSettings(m, sh::make(sh::MakeRandom, 16, 5), 4, sh::CurveStep);
                s.slice = 3;
                const auto y = runShaper(s, x, 512);
                const double step = maxStep(y);
                const juce::String label = m < 0 ? juce::String("HALF-TIME") : juce::String(sh::moduleName(m));
                logMessage("  " + label + ": largest sample step " + juce::String(step / base, 2) + " x the input's");
                expect(allFinite(y), label);
                // a click is a jump of the order of the signal (0.5); smoothed edges stay a few times the sine's slope
                expect(step < (m == sh::Crush ? 0.6 : 4.0 * base), label);
                for (int block : { 1, 64, 127, 4096 })
                    expect(bitExact(runShaper(s, x, block), y), label + " block " + juce::String(block));
            }
            // garbage in: NaN / inf samples never come out
            auto bad = sine(1.0, 100.0, -6.0);
            bad.setSample(0, 1000, std::numeric_limits<float>::quiet_NaN());
            bad.setSample(1, 2000, std::numeric_limits<float>::infinity());
            sh::Settings all = halfSettings(0, 2, sh::HalfTape);
            for (int m = 0; m < sh::kModules; ++m)
            {
                all.on[static_cast<size_t>(m)] = true;
                all.shapes[static_cast<size_t>(m)] = sh::make(sh::MakeSine);
            }
            expect(allFinite(runShaper(all, bad)));
        }

        beginTest("State: shapes and parameters round-trip; a state from before R19 loads with everything off");
        {
            auto p = std::make_unique<ModulePluginProcessor>(ModuleKind::Revolution);
            p->setParameterValue("halfOn", 1);
            p->setParameterValue("shpFltOn", 1);
            p->setParameterValue("shpFltLow", 333);
            p->setShape(sh::Filter, sh::make(sh::MakeRandom, 16, 9));
            p->setPage(ModulePluginProcessor::Page::Shaper);
            juce::MemoryBlock saved;
            p->getStateInformation(saved);
            auto q = std::make_unique<ModulePluginProcessor>(ModuleKind::Revolution);
            q->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
            expectEquals(q->parameterValue("halfOn"), 1.0);
            expectWithinAbsoluteError(q->parameterValue("shpFltLow"), 333.0, 1.0);
            const auto a = p->getShape(sh::Filter), b = q->getShape(sh::Filter);
            double err = 0.0;
            for (int i = 0; i < sh::kPoints; ++i)
                err = std::max(err, static_cast<double>(std::abs(a[static_cast<size_t>(i)] - b[static_cast<size_t>(i)])));
            expect(err <= 0.5 / 255.0 + 1.0e-6);
            expect(q->getPage() == ModulePluginProcessor::Page::Shaper);
            // strip the R19 parts: an older project
            auto xml = juce::AudioProcessor::getXmlFromBinary(saved.getData(), static_cast<int>(saved.getSize()));
            if (auto* sh2 = xml->getChildByName("SHAPER"))
                xml->removeChildElement(sh2, true);
            for (int i = xml->getNumChildElements(); --i >= 0;)
                if (hpeq::standalone::isAppendedR19(xml->getChildElement(i)->getStringAttribute("id")))
                    xml->removeChildElement(xml->getChildElement(i), true);
            juce::MemoryBlock old;
            juce::AudioProcessor::copyXmlToBinary(*xml, old);
            q->setStateInformation(old.getData(), static_cast<int>(old.getSize()));
            expectEquals(q->parameterValue("halfOn"), 0.0);
            expectEquals(q->parameterValue("shpFltOn"), 0.0);
            expect(q->getShape(sh::Filter) == sh::defaultShape(sh::Filter));
        }

        beginTest("Programs: 225 old programs unchanged, then the SHAPER presets (genre Shaper, the SHAPER page)");
        {
            auto p = std::make_unique<ModulePluginProcessor>(ModuleKind::Revolution);
            const int first = p->getNumPrograms() - static_cast<int>(ModulePluginProcessor::shaperPresets().size());
            expectEquals(first, 225);
            expect(ModulePluginProcessor::shaperPresets().size() >= 50);
            expect(p->shaperPresetFor(first - 1) == nullptr && p->shaperPresetFor(first) != nullptr);
            p->setCurrentProgram(first);
            expect(p->getPage() == ModulePluginProcessor::Page::Shaper);
            // the clean sequencer: with the chain off the plug-in passes the input
            auto c = std::make_unique<ModulePluginProcessor>(ModuleKind::Revolution);
            c->setCurrentProgram(first);
            c->setParameterValue("halfOn", 0);
            const auto loop = drums(2.0);
            const auto y = renderPlugin(*c, loop);
            const double d = differenceDb(segment(y, 4800, 80000), segment(loop, 4800 - c->getLatencySamples(), 80000));
            logMessage("  clean sequencer vs input: " + juce::String(d, 1) + " dB");
            expect(d < -60.0);
        }

        beginTest("Every SHAPER preset does what its name says (measured on synthetic material)");
        {
            const auto drumLoop = drums(9.0);
            const auto pink = noise(9.0, 21, 0.2);
            const auto tone = sine(9.0, 440.0, -9.0);
            auto probe = std::make_unique<ModulePluginProcessor>(ModuleKind::Revolution);
            const int first = probe->getNumPrograms() - static_cast<int>(ModulePluginProcessor::shaperPresets().size());
            int good = 0;
            const int total = static_cast<int>(ModulePluginProcessor::shaperPresets().size());
            for (int i = 0; i < total; ++i)
            {
                const auto& pr = ModulePluginProcessor::shaperPresets()[static_cast<size_t>(i)];
                const juce::String group = pr.group;
                const auto& x = group == "Half-Time" || group == "Stutter / Glitch" || group == "Tape / Speed" || group == "Filter" ? drumLoop
                                : group == "Lo-Fi / Crush" ? tone : pink;
                auto p = std::make_unique<ModulePluginProcessor>(ModuleKind::Revolution);
                p->setCurrentProgram(first + i);
                const auto y = renderPlugin(*p, x);
                const bool finite = allFinite(y);
                const double peak = y.getMagnitude(0, y.getNumSamples());
                // what changed: the difference to the input over bars 2 .. 4 (bar 1 warms the histories)
                const auto ys = segment(y, kBar, 3 * kBar), xs = segment(x, kBar, 3 * kBar);
                const double change = differenceDb(ys, xs);
                const double level = rmsDb(ys) - rmsDb(xs);
                // the group's own measure, over 1/64 bar windows of bars 2 .. 4
                double measure = 0.0, lo = 1.0e9, hi = -1.0e9;
                const int win = kBar / 64;
                bool pass = false;
                juce::String what;
                if (group == "Gate / Pump")
                {
                    for (int w = kBar; w + win <= 4 * kBar; w += win)
                    {
                        const double r = rmsIn(y, w, w + win) - rmsIn(x, w, w + win);
                        lo = std::min(lo, r);
                        hi = std::max(hi, r);
                    }
                    measure = hi - lo;
                    what = "level swing";
                    pass = measure >= 4.5; // SOFT pump: 55 % = -6.9 dB at the beat, -6 dB over a 1/64-bar window
                }
                else if (group == "Filter")
                {
                    // the brightness (zero crossings) or the level of the output against the input, window by window:
                    // a low pass moves the first, a high pass on drums the second
                    double llo = 1.0e9, lhi = -1.0e9;
                    for (int w = kBar; w + win <= 8 * kBar && w + win <= y.getNumSamples(); w += win)
                    {
                        const double r = crossingRate(y, w, w + win);
                        lo = std::min(lo, r);
                        hi = std::max(hi, r);
                        const double lv = rmsIn(y, w, w + win) - rmsIn(x, w, w + win);
                        llo = std::min(llo, lv);
                        lhi = std::max(lhi, lv);
                    }
                    measure = std::max(20.0 * std::log10(hi / std::max(1.0, lo)), lhi - llo);
                    what = "brightness / level swing";
                    pass = measure >= 6.0;
                }
                else if (group == "Space / Pan")
                {
                    double blo = 1.0e9, bhi = -1.0e9;
                    for (int w = kBar; w + win <= 4 * kBar; w += win)
                    {
                        double l = 0, r = 0, side = 0, mid = 0;
                        for (int k = w; k < w + win; ++k)
                        {
                            const double a = y.getSample(0, k), b = y.getSample(1, k);
                            l += a * a;
                            r += b * b;
                            side += 0.25 * (a - b) * (a - b);
                            mid += 0.25 * (a + b) * (a + b);
                        }
                        const double v = 10.0 * std::log10((side + 1e-12) / (mid + 1e-12)), b = 10.0 * std::log10((l + 1e-12) / (r + 1e-12));
                        lo = std::min(lo, v);
                        hi = std::max(hi, v);
                        blo = std::min(blo, b);
                        bhi = std::max(bhi, b);
                    }
                    measure = std::max(std::min(hi - lo, 60.0), bhi - blo); // width (side / mid) or balance (left / right)
                    what = "stereo swing";
                    pass = measure >= 6.0;
                }
                else if (group == "Lo-Fi / Crush")
                {
                    // the part of the output that is not the input (distortion and quantisation), dB to the output
                    measure = change;
                    what = "added grit";
                    pass = measure >= -30.0;
                }
                else
                {
                    // HALF-TIME, STUTTER, TAPE rearrange time: a big difference while the level stays musical
                    measure = change;
                    what = "time change";
                    pass = measure >= -10.0 && level > -14.0;
                }
                const bool ok = finite && peak < 2.0 && pass && change > -40.0;
                good += ok ? 1 : 0;
                logMessage("  " + juce::String(pr.group) + " / " + pr.name + ": " + what + " " + juce::String(measure, 1) + " dB, change "
                           + juce::String(change, 1) + " dB, level " + juce::String(level, 1) + " dB, peak " + juce::String(20.0 * std::log10(peak + 1e-12), 1)
                           + " dBFS" + (ok ? "" : "  <-- FAIL"));
                expect(ok, pr.name);
            }
            logMessage("  " + juce::String(good) + " / " + juce::String(total) + " SHAPER presets pass");
        }

        beginTest("The SHAPER page: opens from SIMPLE, draws a cell, the screen keeps its place");
        {
            auto p = std::make_unique<ModulePluginProcessor>(ModuleKind::Revolution);
            std::unique_ptr<juce::AudioProcessorEditor> e(p->createEditor());
            auto* editor = dynamic_cast<hpeq::standalone::ModulePluginEditor*>(e.get());
            expect(editor != nullptr && editor->getShaperPage() != nullptr);
            if (editor == nullptr || editor->getShaperPage() == nullptr)
                return;
            auto* page = editor->getShaperPage();
            p->setPage(ModulePluginProcessor::Page::Shaper);
            editor->resized();
            page->selectModule(sh::Volume);
            page->setGrid(4);
            const auto screen = hpeq::ui::HamloRevolutionShaperPage::screenArea();
            page->drawAt({ screen.getX() + 5.0f, screen.getBottom() - 6.0f }, false); // the first quarter to the bottom
            const auto s = p->getShape(sh::Volume);
            expect(s[0] == 0.0f && s[15] == 0.0f && s[16] != 0.0f);
            page->applyMaker(sh::MakeSquare);
            expect(p->getShape(sh::Volume) == sh::make(sh::MakeSquare, 4));
            juce::Image shot(juce::Image::ARGB, editor->getWidth(), editor->getHeight(), true);
            {
                juce::Graphics g(shot);
                editor->paintEntireComponent(g, true);
            }
            expect(shot.isValid());
        }
    }
};

static ShaperTests shaperTests;
} // namespace hamlo::test
