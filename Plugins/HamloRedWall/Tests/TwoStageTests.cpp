// 0.4.0 TWO STAGE (docs/REDWALL_TWO_STAGE.md): T1 off = the one-stage limiter bit-identical, T10 blocks bit-identical,
// T11 older states load with it off; plus LIMIT, finiteness, ATTACK / TRANSIENTS change the sound, the page lever.

#include <cmath>
#include <memory>

#include <juce_audio_processors/juce_audio_processors.h>

#include "Plugin/HamloRedWallEditor.h"
#include "Plugin/HamloRedWallProcessor.h"
#include "Plugin/Parameters.h"
#include "TestSignals.h"
#include "UI/HamloRedWallPanel.h"

namespace hamlo::test
{
using redwall::HamloRedWallProcessor;

namespace
{
juce::AudioBuffer<float> run(HamloRedWallProcessor& p, const juce::AudioBuffer<float>& x, int block, int prepared = -1)
{
    p.prepareToPlay(kFs, prepared > 0 ? prepared : block);
    auto y = x;
    juce::MidiBuffer midi;
    for (int start = 0; start < y.getNumSamples(); start += block)
    {
        juce::AudioBuffer<float> view(y.getArrayOfWritePointers(), y.getNumChannels(), start, juce::jmin(block, y.getNumSamples() - start));
        p.processBlock(view, midi);
    }
    return y;
}

bool finite(const juce::AudioBuffer<float>& y)
{
    for (int ch = 0; ch < y.getNumChannels(); ++ch)
        for (int i = 0; i < y.getNumSamples(); ++i)
            if (!std::isfinite(y.getSample(ch, i)))
                return false;
    return true;
}
} // namespace

class TwoStageTests final : public juce::UnitTest
{
public:
    TwoStageTests() : juce::UnitTest("Two stage", "HamloRedWall") {}

    void runTest() override
    {
        const auto loop = drums(2.0);

        beginTest("T1: TWO STAGE off - ATTACK and TRANSIENTS change nothing (every style, engine, true peak, link): the one-stage output bit-identical");
        for (int style = 0; style < 3; ++style)
            for (int engine = 0; engine < 2; ++engine)
                for (int tp = 0; tp < 2; ++tp)
                {
                    const auto set = [&](HamloRedWallProcessor& p)
                    {
                        p.setParameterValue("thresholdDb", -8.0);
                        p.setParameterValue("style", style);
                        p.setParameterValue("engine", engine);
                        p.setParameterValue("truePeak", tp);
                        p.setParameterValue("link", 0.6);
                    };
                    HamloRedWallProcessor ref, p;
                    set(ref);
                    set(p);
                    p.setParameterValue("attackMs", 3.0);
                    p.setParameterValue("transientLink", 0.1);
                    expect(bitExact(run(p, loop, 512), run(ref, loop, 512)), "style " + juce::String(style) + " engine " + juce::String(engine) + " tp " + juce::String(tp));
                }

        beginTest("TWO STAGE on: LIMIT holds (drums +18 dB, every style, true peak on / off, ATTACK 1 / 150 / 1000, TRANSIENTS 0 / 1), finite, and it differs from one stage");
        {
            auto hot = loop;
            hot.applyGain(juce::Decibels::decibelsToGain(18.0f));
            const float ceiling = std::pow(10.0f, -1.0f / 20.0f) + 1.0e-5f;
            for (int style = 0; style < 3; ++style)
                for (int tp = 0; tp < 2; ++tp)
                    for (const double attack : { 1.0, 150.0, 1000.0 })
                        for (const double tl : { 0.0, 1.0 })
                        {
                            HamloRedWallProcessor p;
                            p.setParameterValue("style", style);
                            p.setParameterValue("truePeak", tp);
                            p.setParameterValue("twoStage", 1.0);
                            p.setParameterValue("attackMs", attack);
                            p.setParameterValue("transientLink", tl);
                            const auto y = run(p, hot, 512);
                            expect(finite(y) && y.getMagnitude(0, y.getNumSamples()) <= ceiling,
                                   "style " + juce::String(style) + " tp " + juce::String(tp) + " attack " + juce::String(attack) + " transients " + juce::String(tl));
                        }
            HamloRedWallProcessor one, two;
            for (auto* q : { &one, &two })
                q->setParameterValue("thresholdDb", -9.0);
            two.setParameterValue("twoStage", 1.0);
            expect(!bitExact(run(one, loop, 512), run(two, loop, 512)));
        }

        beginTest("ATTACK and TRANSIENTS change the sound when TWO STAGE is on");
        {
            const auto with = [&](double attack, double tl)
            {
                HamloRedWallProcessor p;
                p.setParameterValue("thresholdDb", -9.0);
                p.setParameterValue("link", 1.0);
                p.setParameterValue("twoStage", 1.0);
                p.setParameterValue("attackMs", attack);
                p.setParameterValue("transientLink", tl);
                return run(p, loop, 512);
            };
            expect(!bitExact(with(2.0, 1.0), with(500.0, 1.0)));
            expect(!bitExact(with(150.0, 0.0), with(150.0, 1.0)));
        }

        beginTest("T10: TWO STAGE on, blocks 1 / 64 / 127 / 512 and 4096 after prepare(256) bit-identical, every style");
        for (int style = 0; style < 3; ++style)
        {
            const auto set = [&](HamloRedWallProcessor& p)
            {
                p.setParameterValue("thresholdDb", -9.0);
                p.setParameterValue("style", style);
                p.setParameterValue("twoStage", 1.0);
                p.setParameterValue("attackMs", 40.0);
                p.setParameterValue("transientLink", 0.3);
                p.setParameterValue("link", 0.7);
                p.setParameterValue("drive", 0.4);
            };
            HamloRedWallProcessor ref;
            set(ref);
            const auto expected = run(ref, loop, 256);
            for (int block : { 1, 64, 127, 512 })
            {
                HamloRedWallProcessor p;
                set(p);
                expect(bitExact(run(p, loop, block), expected), "style " + juce::String(style) + ", block " + juce::String(block));
            }
            HamloRedWallProcessor big;
            set(big);
            expect(bitExact(run(big, loop, 4096, 256), expected), "style " + juce::String(style) + ", block 4096 after prepare(256)");
        }

        beginTest("T11: a state without the 0.4.0 parameters loads with TWO STAGE off and their defaults (even into an instance that had it on)");
        {
            HamloRedWallProcessor old;
            old.setParameterValue("thresholdDb", -5.0);
            juce::MemoryBlock block;
            old.getStateInformation(block);
            auto xml = juce::AudioProcessor::getXmlFromBinary(block.getData(), static_cast<int>(block.getSize()));
            expect(xml != nullptr);
            for (const char* id : { "twoStage", "attackMs", "transientLink" })
                if (auto* e = xml->getChildByAttribute("id", id))
                    xml->removeChildElement(e, true);
            juce::MemoryBlock stripped;
            juce::AudioProcessor::copyXmlToBinary(*xml, stripped);
            HamloRedWallProcessor p;
            p.setParameterValue("twoStage", 1.0);
            p.setParameterValue("attackMs", 5.0);
            p.setParameterValue("transientLink", 0.0);
            p.setStateInformation(stripped.getData(), static_cast<int>(stripped.getSize()));
            expectEquals(juce::roundToInt(p.parameterValue("twoStage")), 0);
            expectWithinAbsoluteError(p.parameterValue("attackMs"), 150.0, 1.0e-2);
            expectWithinAbsoluteError(p.parameterValue("transientLink"), 1.0, 1.0e-4);
            expectWithinAbsoluteError(p.parameterValue("thresholdDb"), -5.0, 1.0e-3);
            expectEquals(juce::roundToInt(p.parameterValue("engine")), 1, "the state carries engine V2");
        }

        beginTest("Page: the TWO STAGE lever, ATTACK and TRANSIENTS write their parameters");
        {
            HamloRedWallProcessor p;
            std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
            auto* panel = dynamic_cast<ui::HamloRedWallPanel*>(editor->getChildComponent(0));
            expect(panel != nullptr);
            if (panel != nullptr)
            {
                panel->onSwitchChange(ui::HamloRedWallPanel::TwoStage, 1);
                expectEquals(juce::roundToInt(p.parameterValue("twoStage")), 1);
                panel->onKnobChange(ui::HamloRedWallPanel::Attack, 40.0);
                expectWithinAbsoluteError(p.parameterValue("attackMs"), 40.0, 0.05);
                panel->onKnobChange(ui::HamloRedWallPanel::Transients, 0.25);
                expectWithinAbsoluteError(p.parameterValue("transientLink"), 0.25, 1.0e-3);
                expectEquals(ui::HamloRedWallPanel::format(ui::HamloRedWallPanel::Attack, 150.0), juce::String("150 ms"));
                expectEquals(ui::HamloRedWallPanel::format(ui::HamloRedWallPanel::Transients, 0.25), juce::String("25 %"));
            }
        }
    }
};

static TwoStageTests twoStageTests;
} // namespace hamlo::test
