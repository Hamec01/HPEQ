// PresetAudit <plugin.vst3> <material dir> <map.tsv> <out.tsv> [seconds]
// Loads a VST3 as a host would, plays each mapped program over its material clip and measures:
//   change  = residual (latency-aligned output - input) relative to the input, dB (how much the sound changed)
//   level   = output energy - input energy, dB
//   peak    = output peak, dBFS
//   ring    = the largest narrow boost of the output/input spectrum ratio above its own 1/3-octave median, dB
//             (a resonance the plug-in adds; 150 Hz .. 12 kHz), and its frequency
//   tail    = output energy after the clip ends relative to the clip's output energy, dB
// map.tsv rows: <program index>\t<clip file name>  (several rows per program allowed)
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <iostream>
#include <map>

namespace
{
constexpr double kRate = 48000.0;
constexpr int kBlock = 512;

struct PlayHead final : juce::AudioPlayHead
{
    juce::int64 samples = 0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setBpm(120.0);
        p.setTimeSignature(juce::AudioPlayHead::TimeSignature { 4, 4 });
        p.setIsPlaying(true);
        p.setTimeInSamples(samples);
        p.setPpqPosition(static_cast<double>(samples) / kRate * 2.0);
        return p;
    }
};

juce::AudioBuffer<float> readClip(const juce::File& file, double seconds)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr)
        return {};
    const int length = static_cast<int>(std::min<double>(reader->lengthInSamples, seconds * reader->sampleRate));
    juce::AudioBuffer<float> raw(2, length);
    reader->read(&raw, 0, length, 0, true, true);
    if (reader->numChannels == 1)
        raw.copyFrom(1, 0, raw, 0, 0, length);
    if (std::abs(reader->sampleRate - kRate) < 1.0)
        return raw;
    const double ratio = reader->sampleRate / kRate;
    const int outLength = static_cast<int>(length / ratio);
    juce::AudioBuffer<float> out(2, outLength);
    for (int c = 0; c < 2; ++c)
    {
        juce::LagrangeInterpolator interpolator;
        interpolator.process(ratio, raw.getReadPointer(c), out.getWritePointer(c), outLength);
    }
    return out;
}

std::vector<double> spectrum(const juce::AudioBuffer<float>& b, int start, int length)
{
    constexpr int order = 12, size = 1 << order;
    juce::dsp::FFT fft(order);
    juce::dsp::WindowingFunction<float> window(size, juce::dsp::WindowingFunction<float>::hann, false);
    std::vector<double> power(size / 2 + 1, 0.0);
    std::vector<float> frame(2 * size);
    int frames = 0;
    for (int at = start; at + size <= start + length; at += size / 2, ++frames)
    {
        std::fill(frame.begin(), frame.end(), 0.0f);
        for (int i = 0; i < size; ++i)
            frame[static_cast<size_t>(i)] = 0.5f * (b.getSample(0, at + i) + b.getSample(1, at + i));
        window.multiplyWithWindowingTable(frame.data(), size);
        fft.performFrequencyOnlyForwardTransform(frame.data(), true);
        for (int k = 0; k <= size / 2; ++k)
            power[static_cast<size_t>(k)] += static_cast<double>(frame[static_cast<size_t>(k)]) * frame[static_cast<size_t>(k)];
    }
    for (auto& p : power)
        p /= std::max(1, frames);
    return power;
}

double db(double ratio) { return 10.0 * std::log10(std::max(ratio, 1e-30)); }
} // namespace

int main(int argc, char* argv[])
{
    if (argc < 5)
    {
        std::cerr << "usage: PresetAudit <plugin.vst3> <material dir> <map.tsv> <out.tsv> [seconds]\n";
        return 2;
    }
    juce::ScopedJuceInitialiser_GUI gui;
    const double seconds = argc > 5 ? juce::String(argv[5]).getDoubleValue() : 4.0;
    const juce::File pluginFile(juce::String::fromUTF8(argv[1])), materialDir(juce::String::fromUTF8(argv[2]));

    juce::AudioPluginFormatManager manager;
    juce::addDefaultFormatsToManager(manager);
    juce::OwnedArray<juce::PluginDescription> found;
    for (auto* format : manager.getFormats())
        format->findAllTypesForFile(found, pluginFile.getFullPathName());
    if (found.isEmpty())
    {
        std::cerr << "no plug-in in " << pluginFile.getFullPathName() << "\n";
        return 1;
    }
    juce::String error;
    auto plugin = manager.createPluginInstance(*found[0], kRate, kBlock, error);
    if (plugin == nullptr)
    {
        std::cerr << "cannot load: " << error << "\n";
        return 1;
    }
    plugin->enableAllBuses();
    auto layout = plugin->getBusesLayout();
    if (!layout.inputBuses.isEmpty())
        layout.inputBuses.getReference(0) = juce::AudioChannelSet::stereo();
    if (!layout.outputBuses.isEmpty())
        layout.outputBuses.getReference(0) = juce::AudioChannelSet::stereo();
    if (layout.inputBuses.size() > 1) // a sidechain: the key (Kick-0.wav) goes there, for external-key presets
        layout.inputBuses.getReference(1) = juce::AudioChannelSet::stereo();
    plugin->setBusesLayout(layout);
    PlayHead head;
    plugin->setPlayHead(&head);
    plugin->prepareToPlay(kRate, kBlock);

    if (juce::String(argv[3]) == "list")
    {
        juce::String names;
        for (int p = 0; p < plugin->getNumPrograms(); ++p)
            names << p << "\t" << plugin->getProgramName(p) << "\n";
        juce::File(juce::String::fromUTF8(argv[4])).replaceWithText(names);
        return 0;
    }
    std::map<int, juce::StringArray> map;
    juce::StringArray rows;
    juce::File(juce::String::fromUTF8(argv[3])).readLines(rows);
    for (const auto& row : rows)
    {
        const auto cells = juce::StringArray::fromTokens(row, "\t", "");
        if (cells.size() >= 2)
            map[cells[0].getIntValue()].add(cells[1]);
    }
    std::map<juce::String, juce::AudioBuffer<float>> clips;
    const auto key = readClip(materialDir.getChildFile("Kick-0.wav"), seconds);

    juce::String out = "program\tname\tclip\tlatency\tchange_db\tlevel_db\tpeak_dbfs\tring_db\tring_hz\ttail_db\tlate_tail_dbfs\n";
    const int channels = std::max(plugin->getTotalNumInputChannels(), plugin->getTotalNumOutputChannels());
    for (const auto& [program, clipNames] : map)
    {
        if (program < 0 || program >= plugin->getNumPrograms())
            continue;
        for (const auto& clipName : clipNames)
        {
            if (clips.find(clipName) == clips.end())
                clips[clipName] = readClip(materialDir.getChildFile(clipName), seconds);
            const auto& clip = clips[clipName];
            if (clip.getNumSamples() == 0)
                continue;
            plugin->setCurrentProgram(program);
            plugin->reset();
            const int warm = static_cast<int>(0.25 * kRate), tail = static_cast<int>(2.0 * kRate);
            // the latency is read after the run: a plug-in may change it when the program switches its engine
            const int margin = static_cast<int>(0.1 * kRate);
            const int total = warm + clip.getNumSamples() + tail + margin;
            juce::AudioBuffer<float> io(channels, kBlock), result(2, total);
            juce::MidiBuffer midi;
            head.samples = 0;
            for (int at = 0; at < total; at += kBlock)
            {
                const int n = std::min(kBlock, total - at);
                io.setSize(channels, n, false, false, true);
                io.clear();
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < n; ++i)
                    {
                        const int k = at + i - warm;
                        io.setSample(c, i, k >= 0 && k < clip.getNumSamples() ? clip.getSample(c, k) : 0.0f);
                        if (channels >= 4)
                            io.setSample(c + 2, i, k >= 0 && k < key.getNumSamples() ? key.getSample(c, k) : 0.0f);
                    }
                plugin->processBlock(io, midi);
                head.samples += n;
                for (int c = 0; c < 2; ++c)
                    result.copyFrom(c, at, io, std::min(c, io.getNumChannels() - 1), 0, n);
            }
            const int latency = std::min(plugin->getLatencySamples(), margin);
            // aligned: output sample warm + latency + k  <->  input sample k
            juce::AudioBuffer<float> dry(2, clip.getNumSamples() + tail), wet(2, clip.getNumSamples() + tail);
            dry.clear();
            for (int c = 0; c < 2; ++c)
            {
                dry.copyFrom(c, 0, clip, c, 0, clip.getNumSamples());
                wet.copyFrom(c, 0, result, c, warm + latency, clip.getNumSamples() + tail);
            }
            // PRESET_AUDIT_DUMP=<dir>: also write each aligned output as <program>_<clip> (float WAV), for listening
            if (const auto dump = juce::SystemStats::getEnvironmentVariable("PRESET_AUDIT_DUMP", {}); dump.isNotEmpty())
            {
                const juce::File file = juce::File(dump).getChildFile(juce::String(program) + "_" + clipName);
                file.deleteFile();
                juce::WavAudioFormat wav;
                if (auto stream = std::unique_ptr<juce::OutputStream>(file.createOutputStream()))
                    if (auto writer = std::unique_ptr<juce::AudioFormatWriter>(wav.createWriterFor(stream.get(), kRate, 2, 32, {}, 0)))
                    {
                        stream.release();
                        writer->writeFromAudioSampleBuffer(wet, 0, wet.getNumSamples());
                    }
            }
            double dryE = 0, wetE = 0, resE = 0, tailE = 0, peak = 0, lateE = 0;
            const int lateFrom = clip.getNumSamples() + static_cast<int>(0.5 * kRate); // 0.5 .. 2 s after the clip
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < wet.getNumSamples(); ++i)
                {
                    const double x = dry.getSample(c, i), y = wet.getSample(c, i);
                    peak = std::max(peak, std::abs(y));
                    if (i < clip.getNumSamples())
                    {
                        dryE += x * x;
                        wetE += y * y;
                        resE += (y - x) * (y - x);
                    }
                    else
                    {
                        tailE += y * y;
                        if (i >= lateFrom)
                            lateE += y * y;
                    }
                }
            const auto pin = spectrum(dry, 0, dry.getNumSamples()), pout = spectrum(wet, 0, wet.getNumSamples());
            const double binHz = kRate / 4096.0;
            const double inMax = *std::max_element(pin.begin(), pin.end());
            std::vector<double> ratio(pin.size(), 0.0);
            std::vector<bool> valid(pin.size(), false);
            for (size_t k = 1; k < pin.size(); ++k)
                if (pin[k] > inMax * 1e-7 && pout[k] > 0)
                {
                    ratio[k] = db(pout[k] / pin[k]);
                    valid[k] = true;
                }
            double ring = 0, ringHz = 0;
            for (size_t k = 1; k < pin.size(); ++k)
            {
                const double f = static_cast<double>(k) * binHz;
                if (f < 150.0 || f > 12000.0 || !valid[k])
                    continue;
                std::vector<double> around;
                for (size_t j = static_cast<size_t>(std::floor(k / 1.26)); j <= std::min(pin.size() - 1, static_cast<size_t>(std::ceil(k * 1.26))); ++j)
                    if (valid[j])
                        around.push_back(ratio[j]);
                if (around.size() < 5)
                    continue;
                std::vector<double> level;
                for (size_t j = static_cast<size_t>(std::floor(k / 1.26)); j <= std::min(pin.size() - 1, static_cast<size_t>(std::ceil(k * 1.26))); ++j)
                    level.push_back(pin[j]);
                std::nth_element(level.begin(), level.begin() + static_cast<long>(level.size() / 2), level.end());
                if (pin[k] < 0.1 * level[level.size() / 2]) // input 10 dB under its 1/3-octave median: a dip, not a ring
                    continue;
                std::nth_element(around.begin(), around.begin() + static_cast<long>(around.size() / 2), around.end());
                const double excess = ratio[k] - around[around.size() / 2];
                if (excess > ring)
                {
                    ring = excess;
                    ringHz = f;
                }
            }
            out << program << "\t" << plugin->getProgramName(program) << "\t" << clipName << "\t" << latency << "\t"
                << juce::String(db(resE / dryE), 2) << "\t" << juce::String(db(wetE / dryE), 2) << "\t"
                << juce::String(20.0 * std::log10(std::max(peak, 1e-9)), 2) << "\t" << juce::String(ring, 2) << "\t"
                << juce::String(juce::roundToInt(ringHz)) << "\t" << juce::String(db(tailE / std::max(wetE, 1e-30)), 2) << "\t"
                << juce::String(db(lateE / std::max(1, 2 * (wet.getNumSamples() - lateFrom))), 2) << "\n";
        }
    }
    plugin->releaseResources();
    plugin.reset();
    juce::File(juce::String::fromUTF8(argv[4])).replaceWithText(out);
    std::cout << "done " << map.size() << " programs\n";
    return 0;
}
