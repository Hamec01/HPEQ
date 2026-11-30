#pragma once

#include <atomic>
#include <vector>

#include <juce_audio_processors/juce_audio_processors.h>

#include "DSP/DelayLine.h"
#include "DSP/LegacyShirotaCore.h"
#include "DSP/V2Integrated.h"
#include "DSP/Ramp.h"
#include "Standalone/ModuleVariant.h"

namespace hpeq::standalone
{
class ModulePluginProcessor final : public juce::AudioProcessor
{
public:
    explicit ModulePluginProcessor(ModuleKind);
    ~ModulePluginProcessor() override = default;

    void prepareToPlay(double sampleRate, int maximumExpectedSamplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return moduleSpec(kind).productName; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    // Presets pass: the module's factory presets as the host's programs (0 = Default, then the presets
    // HPEQ shows on this module's page).
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioParameterBool* getBypassParameter() const override { return bypassParameter; }

    ModuleKind getKind() const noexcept { return kind; }
    const ModuleSpec& getSpec() const noexcept { return moduleSpec(kind); }
    double parameterValue(const juce::String& id) const noexcept;
    juce::RangedAudioParameter* parameter(const juce::String& id) const noexcept;
    void setParameterValue(const juce::String& id, double actualValue);
    bool isModuleOn() const noexcept { return bypassParameter != nullptr && !bypassParameter->get(); }
    double getHostBpm() const noexcept { return hostBpm.load(std::memory_order_relaxed); }
    const dsp::LegacyShirotaCore& moduleNode() const noexcept { return engine; }
    struct ModernReading {double correlation,guardDb,azimuth;};
    ModernReading modernReading() const noexcept {return {modernCorrelation.load(),modernGuard.load(),modernPosition.load()};}
    bool presetModified() const noexcept;
    // owner 2026-11-30: a new instance (no project state, no program chosen) opens SIMPLE on the modern engine;
    // projects keep their saved engine. Called by the editor; true when it switched.
    bool startModernIfFresh();

private:
    dsp::FxSlotParams currentSlot(bool active) const noexcept;
    dsp::Transport currentTransport() noexcept;

    ModuleKind kind;
    juce::AudioProcessorValueTreeState parameters;
    std::vector<std::atomic<float>*> rawValues;
    juce::AudioParameterBool* bypassParameter = nullptr;

    dsp::LegacyShirotaCore engine;
    dsp::V2Integrated modern;
    std::array<std::atomic<float>*,dsp::v2::kControlCount> modernRaw{};
    std::array<std::atomic<float>,12+dsp::v2::kControlCount> programAnchor{};
    std::atomic<bool> loadedModified{false};
    std::atomic<bool> freshInstance{false};
    void captureProgramAnchor() noexcept;
    dsp::v2::Controls modernControls() const noexcept;
    juce::AudioBuffer<float> modernBuffer;
    dsp::LinearRamp modernAmount;
    bool previousModern=false;
    int modernWarm=0,modeSteps=1,warmSteps=1;
    std::atomic<double> modernCorrelation{1},modernGuard{0},modernPosition{0};
    juce::AudioBuffer<float> dry;
    dsp::AlignmentDelay wetAlign, dryAlign;
    dsp::LinearRamp wetAmount;
    int maximumBlockSize = 1;
    int currentProgram = 0;
    int fixedLatency = 0;
    int bypassRampSteps = 1;
    std::atomic<double> currentSampleRate { 48000.0 };
    std::atomic<double> hostBpm { 120.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModulePluginProcessor)
};
} // namespace hpeq::standalone
