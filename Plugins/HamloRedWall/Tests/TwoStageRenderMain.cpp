// HamloRedWall_TwoStageRender <material dir> <out dir> [report.md]
// docs/REDWALL_TWO_STAGE.md: every 0.4.0 TWO STAGE preset and its ONE-stage twin (the same values, TWO STAGE off) on
// mix1..3 and drumbus (whole files, 48 kHz). Writes <out dir>/<material>/<preset> [one|two].wav and a table: loudness
// gain (BS.1770), output sample peak, and the "low-end ripple" - the RMS of the 20 .. 120 Hz band of (output - input
// scaled by the mean gain) relative to that band of the output, a proxy for how much the gain moves the bass.

#include <cmath>
#include <iostream>
#include <vector>

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "Plugin/HamloRedWallProcessor.h"
#include "Plugin/Presets.h"

namespace
{
using hamlo::redwall::HamloRedWallProcessor;
constexpr double kFs = 48000.0;
constexpr int kBlock = 512;

juce::AudioBuffer<float> load(const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r(formats.createReaderFor(file));
    if (r == nullptr)
        return {};
    juce::AudioBuffer<float> x(2, static_cast<int>(r->lengthInSamples));
    r->read(&x, 0, x.getNumSamples(), 0, true, true);
    return x;
}

void save(const juce::File& file, const juce::AudioBuffer<float>& y)
{
    file.getParentDirectory().createDirectory();
    file.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(new juce::FileOutputStream(file), kFs, 2, 24, {}, 0));
    if (w != nullptr)
        w->writeFromAudioSampleBuffer(y, 0, y.getNumSamples());
}

juce::AudioBuffer<float> render(const juce::AudioBuffer<float>& x, int program, bool two)
{
    HamloRedWallProcessor p;
    p.setCurrentProgram(program);
    p.setParameterValue("twoStage", two ? 1.0 : 0.0);
    p.prepareToPlay(kFs, kBlock);
    const int latency = p.getLatencySamples();
    juce::AudioBuffer<float> y(2, x.getNumSamples() + latency);
    y.clear();
    for (int ch = 0; ch < 2; ++ch)
        y.copyFrom(ch, 0, x, ch, 0, x.getNumSamples());
    juce::MidiBuffer midi;
    for (int start = 0; start < y.getNumSamples(); start += kBlock)
    {
        juce::AudioBuffer<float> view(y.getArrayOfWritePointers(), 2, start, juce::jmin(kBlock, y.getNumSamples() - start));
        p.processBlock(view, midi);
    }
    juce::AudioBuffer<float> out(2, x.getNumSamples());
    for (int ch = 0; ch < 2; ++ch)
        out.copyFrom(ch, 0, y, ch, latency, x.getNumSamples());
    return out;
}

double lufs(const juce::AudioBuffer<float>& x)
{
    const double b1[3] { 1.53512485958697, -2.69169618940638, 1.19839281085285 }, a1[3] { 1.0, -1.69065929318241, 0.73248077421585 };
    const double b2[3] { 1.0, -2.0, 1.0 }, a2[3] { 1.0, -1.99004745483398, 0.99007225036621 };
    const int block = static_cast<int>(0.4 * kFs), hop = block / 4, n = x.getNumSamples();
    std::vector<double> sq(static_cast<size_t>(n), 0.0);
    for (int ch = 0; ch < x.getNumChannels(); ++ch)
    {
        double s1[2] {}, s2[2] {};
        for (int i = 0; i < n; ++i)
        {
            const double in = x.getSample(ch, i);
            const double y1 = b1[0] * in + s1[0];
            s1[0] = b1[1] * in - a1[1] * y1 + s1[1];
            s1[1] = b1[2] * in - a1[2] * y1;
            const double y2 = b2[0] * y1 + s2[0];
            s2[0] = b2[1] * y1 - a2[1] * y2 + s2[1];
            s2[1] = b2[2] * y1 - a2[2] * y2;
            sq[static_cast<size_t>(i)] += y2 * y2;
        }
    }
    std::vector<double> powers;
    for (int s = 0; s + block <= n; s += hop)
    {
        double e = 0.0;
        for (int i = s; i < s + block; ++i)
            e += sq[static_cast<size_t>(i)];
        powers.push_back(e / block);
    }
    const auto gated = [&](double floorLufs)
    {
        double sum = 0.0;
        int k = 0;
        for (double p : powers)
            if (-0.691 + 10.0 * std::log10(p + 1.0e-30) > floorLufs)
            {
                sum += p;
                ++k;
            }
        return k > 0 ? sum / k : 1.0e-30;
    };
    return -0.691 + 10.0 * std::log10(gated(-0.691 + 10.0 * std::log10(gated(-70.0)) - 10.0));
}

// 20 .. 120 Hz band (two 2nd-order sections each way), mono sum
std::vector<double> lowBand(const juce::AudioBuffer<float>& x)
{
    const auto biquad = [](std::vector<double>& v, bool high, double hz)
    {
        const double w = 2.0 * juce::MathConstants<double>::pi * hz / kFs, c = std::cos(w), al = std::sin(w) / (2.0 * 0.7071);
        const double b0 = high ? (1 + c) / 2 : (1 - c) / 2, b1 = high ? -(1 + c) : 1 - c, a0 = 1 + al, a1 = -2 * c, a2 = 1 - al;
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
        for (auto& s : v)
        {
            const double y = (b0 * s + b1 * x1 + b0 * x2 - a1 * y1 - a2 * y2) / a0;
            x2 = x1;
            x1 = s;
            y2 = y1;
            y1 = y;
            s = y;
        }
    };
    std::vector<double> v(static_cast<size_t>(x.getNumSamples()));
    for (int i = 0; i < x.getNumSamples(); ++i)
        v[static_cast<size_t>(i)] = 0.5 * (x.getSample(0, i) + x.getSample(1, i));
    for (int k = 0; k < 2; ++k)
    {
        biquad(v, true, 20.0);
        biquad(v, false, 120.0);
    }
    return v;
}

double rippleDb(const juce::AudioBuffer<float>& in, const juce::AudioBuffer<float>& out)
{
    const auto a = lowBand(in), b = lowBand(out);
    double ab = 0, aa = 0, bb = 0;
    for (size_t i = 0; i < a.size(); ++i)
    {
        ab += a[i] * b[i];
        aa += a[i] * a[i];
        bb += b[i] * b[i];
    }
    const double g = ab / (aa + 1e-30); // the mean gain on the band
    double e = 0;
    for (size_t i = 0; i < a.size(); ++i)
        e += (b[i] - g * a[i]) * (b[i] - g * a[i]);
    return 10.0 * std::log10(e / (bb + 1e-30) + 1e-30);
}
} // namespace

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 3)
    {
        std::cout << "usage: HamloRedWall_TwoStageRender <material dir> <out dir> [report.md]\n";
        return 2;
    }
    const auto cwd = juce::File::getCurrentWorkingDirectory();
    const auto dir = cwd.getChildFile(argv[1]), out = cwd.getChildFile(argv[2]);
    const auto& list = hamlo::redwall::factoryPresets();
    juce::String table = "| Preset | Material | Loudness gain ONE -> TWO (LU) | Peak ONE / TWO (dBFS) | Low-end ripple ONE -> TWO (dB) |\n|---|---|---|---|---|\n";
    bool finite = true;
    for (const char* m : { "mix1", "mix2", "mix3", "drumbus" })
    {
        const auto x = load(dir.getChildFile(juce::String(m) + ".wav"));
        if (x.getNumSamples() == 0)
            continue;
        const double in = lufs(x);
        for (size_t i = 0; i < list.size(); ++i)
        {
            const juce::String name(list[i].name);
            if (!name.startsWith("Two Stage"))
                continue;
            const int program = static_cast<int>(i) + 1;
            const auto one = render(x, program, false), two = render(x, program, true);
            for (const auto* y : { &one, &two })
                for (int ch = 0; ch < 2; ++ch)
                    for (int s = 0; s < y->getNumSamples(); ++s)
                        finite = finite && std::isfinite(y->getSample(ch, s));
            save(out.getChildFile(m).getChildFile(name + " one.wav"), one);
            save(out.getChildFile(m).getChildFile(name + " two.wav"), two);
            const auto peak = [](const juce::AudioBuffer<float>& y) { return 20.0 * std::log10(y.getMagnitude(0, y.getNumSamples()) + 1e-12); };
            const juce::String row = "| " + name + " | " + m + " | " + juce::String(lufs(one) - in, 2) + " -> " + juce::String(lufs(two) - in, 2) + " | "
                                     + juce::String(peak(one), 2) + " / " + juce::String(peak(two), 2) + " | " + juce::String(rippleDb(x, one), 1) + " -> "
                                     + juce::String(rippleDb(x, two), 1) + " |\n";
            std::cout << row;
            table << row;
        }
    }
    table << "\nEvery sample finite: " << (finite ? "yes" : "NO") << "\n";
    if (argc > 3)
        cwd.getChildFile(argv[3]).replaceWithText("# HamloRedWall 0.4.0: TWO STAGE presets against their ONE-stage twins\n\n"
                                                  "Rendered by `HamloRedWall_TwoStageRender` on the drive-D material of docs/REDWALL_TWO_STAGE.md. "
                                                  "Low-end ripple: the 20 .. 120 Hz band of (output - input x its mean gain) re that band of the output "
                                                  "- how much the limiter's gain moves the bass (lower = cleaner).\n\n" + table);
    return finite ? 0 : 1;
}
