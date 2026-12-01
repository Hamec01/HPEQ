// R19: render SHAPER presets offline through the whole plug-in on a WAV file and print what changed.
//   HamloRevolution_ShaperRender <input.wav> <output dir> [bpm = 120] [seconds = 16] [name filter]
// Every SHAPER preset whose name contains the filter (all without one) is rendered at the file's rate with the host
// transport playing from bar 1 at `bpm`; <output dir>/<preset>.wav (24-bit) and a line of measures per preset:
// level change, difference to the input, peak, the largest sample step (clicks), and NaN / inf.
#include <cmath>
#include <iostream>
#include <memory>

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include "Standalone/ModulePluginProcessor.h"
#include "TestSignals.h"

namespace
{
using hpeq::standalone::ModuleKind;
using hpeq::standalone::ModulePluginProcessor;

struct PlayHead final : juce::AudioPlayHead
{
    double bpm = 120.0, sampleRate = 48000.0;
    long long sample = 0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setBpm(bpm);
        info.setIsPlaying(true);
        info.setTimeInSamples(sample);
        info.setPpqPosition(static_cast<double>(sample) * bpm / (60.0 * sampleRate));
        return info;
    }
};

double rms(const juce::AudioBuffer<float>& x, int from, int to)
{
    double s = 0.0;
    for (int ch = 0; ch < x.getNumChannels(); ++ch)
        for (int i = from; i < to; ++i)
            s += static_cast<double>(x.getSample(ch, i)) * x.getSample(ch, i);
    return s / std::max(1, (to - from) * x.getNumChannels());
}
} // namespace

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 3)
    {
        std::cout << "usage: HamloRevolution_ShaperRender <input.wav> <output dir> [bpm] [seconds] [filter]\n";
        return 2;
    }
    const juce::File input(juce::String::fromUTF8(argv[1])), outDir(juce::String::fromUTF8(argv[2]));
    const double bpm = argc > 3 ? juce::String(argv[3]).getDoubleValue() : 120.0;
    const double seconds = argc > 4 ? juce::String(argv[4]).getDoubleValue() : 16.0;
    const juce::String filter = argc > 5 ? juce::String::fromUTF8(argv[5]) : juce::String();
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    double fs = hamlo::test::kFs;
    juce::AudioBuffer<float> x;
    if (juce::String(argv[1]) == "synthetic") // the tests' 120 BPM drum loop
        x = hamlo::test::drums(seconds);
    else
    {
        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(input));
        if (reader == nullptr)
        {
            std::cout << "cannot read " << input.getFullPathName() << "\n";
            return 1;
        }
        fs = reader->sampleRate;
        const int len = static_cast<int>(std::min<double>(static_cast<double>(reader->lengthInSamples), seconds * fs));
        x.setSize(2, len);
        reader->read(&x, 0, len, 0, true, true);
        if (reader->numChannels == 1)
            x.copyFrom(1, 0, x, 0, 0, len);
    }
    const int n = x.getNumSamples();
    outDir.createDirectory();

    const auto& list = ModulePluginProcessor::shaperPresets();
    auto probe = std::make_unique<ModulePluginProcessor>(ModuleKind::Revolution, true);
    const int first = probe->getNumPrograms() - static_cast<int>(list.size());
    std::cout << "input " << input.getFileName() << ", " << n / fs << " s at " << fs << " Hz, " << bpm << " BPM\n";
    std::cout << "preset\tlevel dB\tdiff dB\tpeak dBFS\tmax step\tinput max step\tfinite\n";
    double inStep = 0.0;
    for (int ch = 0; ch < 2; ++ch)
        for (int i = 1; i < n; ++i)
            inStep = std::max(inStep, static_cast<double>(std::abs(x.getSample(ch, i) - x.getSample(ch, i - 1))));
    int failures = 0;
    for (int i = 0; i < static_cast<int>(list.size()); ++i)
    {
        const juce::String name = list[static_cast<size_t>(i)].name;
        if (filter.isNotEmpty() && !name.containsIgnoreCase(filter))
            continue;
        auto p = std::make_unique<ModulePluginProcessor>(ModuleKind::Revolution, true);
        PlayHead head;
        head.bpm = bpm;
        head.sampleRate = fs;
        p->setPlayHead(&head);
        p->setCurrentProgram(first + i);
        constexpr int block = 512;
        p->prepareToPlay(fs, block);
        auto y = x;
        juce::MidiBuffer midi;
        for (int start = 0; start < n; start += block)
        {
            head.sample = start;
            juce::AudioBuffer<float> view(y.getArrayOfWritePointers(), 2, start, std::min(block, n - start));
            p->processBlock(view, midi);
        }
        bool finite = true;
        double step = 0.0, d = 0.0;
        for (int ch = 0; ch < 2; ++ch)
            for (int k = 0; k < n; ++k)
            {
                const float v = y.getSample(ch, k);
                finite = finite && std::isfinite(v);
                if (k > 0)
                    step = std::max(step, static_cast<double>(std::abs(v - y.getSample(ch, k - 1))));
                const double e = static_cast<double>(v) - x.getSample(ch, k);
                d += e * e;
            }
        const double level = 10.0 * std::log10((rms(y, 0, n) + 1e-20) / (rms(x, 0, n) + 1e-20));
        const double diff = 10.0 * std::log10((d / (2.0 * n) + 1e-20) / (rms(x, 0, n) + 1e-20));
        const double peak = 20.0 * std::log10(y.getMagnitude(0, n) + 1e-12);
        failures += finite ? 0 : 1;
        std::cout << name << "\t" << juce::String(level, 1) << "\t" << juce::String(diff, 1) << "\t" << juce::String(peak, 1) << "\t"
                  << juce::String(step, 3) << "\t" << juce::String(inStep, 3) << "\t" << (finite ? "yes" : "NO") << "\n";
        auto file = outDir.getChildFile(juce::File::createLegalFileName(name) + ".wav");
        file.deleteFile();
        juce::WavAudioFormat wav;
        if (auto stream = file.createOutputStream())
        {
            std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.get(), fs, 2, 24, {}, 0));
            if (writer != nullptr)
            {
                stream.release();
                writer->writeFromAudioSampleBuffer(y, 0, n);
            }
        }
        p->setPlayHead(nullptr);
    }
    return failures == 0 ? 0 : 1;
}
