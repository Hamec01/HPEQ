#include "Standalone/QuickControls.h"
#include "Standalone/ModulePluginProcessor.h"
#include "TestSignals.h"
#include "AllocationAudit.h"
#include <cstring>
#include <memory>

namespace
{
using namespace hpeq::standalone;
std::unique_ptr<ModulePluginProcessor> instance(int style=0)
{
    auto p=std::make_unique<ModulePluginProcessor>(ModuleKind::Echo);
    p->setQuickEnabled(true);p->setParameterValue("quickStyle",style);p->setParameterValue("quickSync",0);
    p->setParameterValue("quickTime",.4);p->setParameterValue("quickMotion",.65);p->setParameterValue("quickSpace",.35);
    return p;
}
void process(ModulePluginProcessor& p,juce::AudioBuffer<float>& out,int start,int end,int block)
{
    juce::MidiBuffer midi;
    for(int pos=start;pos<end;pos+=block)
    {juce::AudioBuffer<float> part(out.getArrayOfWritePointers(),2,pos,juce::jmin(block,end-pos));p.processBlock(part,midi);}
}
class QuickTests final:public juce::UnitTest
{
public:
    QuickTests():juce::UnitTest("Quick Note Score","HamloEcho"){}
    void runTest() override
    {
        beginTest("Append-only contract, deterministic bounded recipes and retained shared controls");
        expectEquals(scoreparam::BaseCount,143);expectEquals(static_cast<int>(scoreparam::Count),150); // 149 + scoreKeepDry (2026-11-30)
        double previous=0;
        for(int i=0;i<=10;++i)
        {
            const int d=quickDivision(static_cast<float>(i)/10);const double beats=hamlo::echo::divisionBeats(d);
            expect(beats>previous,"TIME divisions must increase monotonically");previous=beats;
            expectEquals(quickDivision(quickTimeForDivision(d)),d,"Typed timing must select the same division");
        }
        for(int style=0;style<8;++style)for(float macro:{0.f,.5f,1.f})for(bool sync:{false,true})
        {
            const auto a=quickRecipe(style,macro,macro,macro,sync),b=quickRecipe(style,macro,macro,macro,sync);
            bool valid=true,identical=true;
            for(int i=0;i<scoreparam::BaseCount;++i)
            {
                const auto& spec=scoreParameterSpecs()[static_cast<size_t>(i)];const float v=a.actual(i);
                valid=valid&&std::isfinite(v)&&v>=spec.minimum&&v<=spec.maximum;
                identical=identical&&a.normalised[static_cast<size_t>(i)]==b.normalised[static_cast<size_t>(i)];
            }
            expect(valid,quickName(style));expect(identical);
            for(int i:{scoreparam::Mix,scoreparam::Output,scoreparam::Routing,scoreparam::MixLock,scoreparam::Freeze,scoreparam::Octaves})expect(!a.applies[static_cast<size_t>(i)]);
        }
        beginTest("Quick disabled by Default and old projects; zero Mix remains exact dry");
        {
            auto p=instance();const auto input=hamlo::test::drums(.6);auto out=input;p->prepareToPlay(48000,256);process(*p,out,0,out.getNumSamples(),127);
            expect(hamlo::test::bitExact(out,input));p->setCurrentProgram(0);expectEquals(static_cast<int>(p->parameterValue("quickEnabled")),0);
            for(int program=1;program<208;++program){p->setCurrentProgram(program);expectEquals(static_cast<int>(p->parameterValue("quickEnabled")),0);}
            const auto old=juce::File(__FILE__).getParentDirectory().getParentDirectory().getChildFile("out/m0/fixtures/program_0_48000_ch2.state");juce::MemoryBlock state;
            if(old.existsAsFile())
            {expect(old.loadFileAsData(state));p->setQuickEnabled(true);p->setStateInformation(state.getData(),static_cast<int>(state.getSize()));expectEquals(static_cast<int>(p->parameterValue("quickEnabled")),0);}
            else logMessage("SKIP: machine-local M0 archive absent; generated pre-Quick Score migration still runs below");
        }
        beginTest("Pre-Quick Score states preserve clean/modified labels and reset new macros");
        {
            auto p=instance();p->setCurrentProgram(20);auto state=p->valueTreeState().copyState();
            uint64_t fingerprint=1469598103934665603ull;
            const auto append=[&](const juce::String& id){const float v=p->valueTreeState().getRawParameterValue(id)->load();uint32_t bits=0;std::memcpy(&bits,&v,sizeof(bits));fingerprint=(fingerprint^bits)*1099511628211ull;};
            for(const auto& spec:p->getSpec().parameters)append(spec.id);
            for(int i=0;i<scoreparam::BaseCount;++i)append(scoreParameterSpecs()[static_cast<size_t>(i)].id);
            for(int i=scoreparam::BaseCount;i<scoreparam::Count;++i)state.removeChild(state.getChildWithProperty("id",scoreParameterSpecs()[static_cast<size_t>(i)].id),nullptr);
            state.setProperty("recipeHash",juce::String::toHexString(static_cast<juce::int64>(fingerprint)),nullptr);state.setProperty("selectedProgram",20,nullptr);
            for(bool modified:{false,true})
            {
                if(modified)state.getChildWithProperty("id","tap1Note").setProperty("value",61,nullptr);
                const auto xml=state.createXml();juce::MemoryBlock bytes;juce::AudioProcessor::copyXmlToBinary(*xml,bytes);
                p->setQuickEnabled(true);p->setStateInformation(bytes.getData(),static_cast<int>(bytes.getSize()));
                expect(p->presetModified()==modified);expectEquals(static_cast<int>(p->parameterValue("quickEnabled")),0);
            }
        }
        beginTest("Quick temporary recipe, exact transfer and uninterrupted audio for all eight moves");
        const auto input=hamlo::test::drums(1.2);
        for(int style=0;style<8;++style)
        {
            auto p=instance(style),q=instance(style);p->setParameterValue("tap3Note",51);p->setParameterValue("scoreMix",.7);q->setParameterValue("scoreMix",.7);
            const auto recipe=quickRecipe(style,static_cast<float>(p->parameterValue("quickTime")),static_cast<float>(p->parameterValue("quickMotion")),static_cast<float>(p->parameterValue("quickSpace")),false);
            p->setQuickEnabled(false);expectWithinAbsoluteError(p->parameterValue("tap3Note"),51.,0.);p->setQuickEnabled(true);
            p->prepareToPlay(48000,256);q->prepareToPlay(48000,256);auto a=input,b=input;
            const int split=10001;process(*p,a,0,split,127);process(*q,b,0,split,127);
            p->expandQuickToScore();expectEquals(static_cast<int>(p->parameterValue("quickEnabled")),0);
            for(int i=0;i<scoreparam::BaseCount;++i)if(recipe.applies[static_cast<size_t>(i)])
                expectEquals(p->valueTreeState().getRawParameterValue(scoreParameterSpecs()[static_cast<size_t>(i)].id)->load(),recipe.actual(i),scoreParameterSpecs()[static_cast<size_t>(i)].id);
            process(*p,a,split,a.getNumSamples(),127);process(*q,b,split,b.getNumSamples(),127);
            expect(hamlo::test::bitExact(a,b),juce::String(quickName(style))+" transfer must not restart, fade or alter the running sound");
            bool finite=true;double difference=0;
            for(int ch=0;ch<2;++ch)for(int i=0;i<a.getNumSamples();++i){finite=finite&&std::isfinite(a.getSample(ch,i));difference+=std::abs(a.getSample(ch,i)-input.getSample(ch,i));}
            expect(finite&&difference>1,quickName(style));
            juce::MemoryBlock state;q->getStateInformation(state);auto restored=instance();restored->setStateInformation(state.getData(),static_cast<int>(state.getSize()));
            for(const auto& spec:scoreParameterSpecs())expectWithinAbsoluteError(restored->parameterValue(spec.id),q->parameterValue(spec.id),1e-4,spec.id);
        }
        beginTest("Maximum controls remain finite and bounded on a dense input, all eight moves");
        for(int style=0;style<8;++style)
        {
            auto p=instance(style);p->setParameterValue("scoreMix",1);p->setParameterValue("quickTime",0);p->setParameterValue("quickMotion",1);p->setParameterValue("quickSpace",1);
            p->prepareToPlay(48000,256);auto out=hamlo::test::drums(3);process(*p,out,0,out.getNumSamples(),127);
            bool finite=true;for(int ch=0;ch<2;++ch)for(int i=0;i<out.getNumSamples();++i)finite=finite&&std::isfinite(out.getSample(ch,i));
            expect(finite&&out.getMagnitude(0,out.getNumSamples())<16,quickName(style));
        }
        beginTest("Macro, move and tempo events are block invariant and prepared processing allocates zero");
        struct Playhead:juce::AudioPlayHead
        {double bpm=120;juce::Optional<PositionInfo> getPosition()const override{PositionInfo p;p.setBpm(bpm);p.setIsPlaying(true);return p;}};
        const auto render=[&](int block,bool allocations)
        {
            auto p=instance();p->setParameterValue("scoreMix",.65);p->setParameterValue("quickSync",1);Playhead ph;p->setPlayHead(&ph);p->prepareToPlay(48000,256);
            auto out=input;juce::MidiBuffer midi;size_t count=0;const int events[]{0,7011,14001,22003,30001,38009,45007,50001,out.getNumSamples()};
            for(int e=0;e<8;++e)
            {
                p->setParameterValue("quickStyle",e);p->setParameterValue("quickMotion",e/7.);p->setParameterValue("quickSpace",e/9.);p->setParameterValue("quickTime",.1+.025*e);ph.bpm=e%2?174:90;
                for(int pos=events[e];pos<events[e+1];pos+=block)
                {
                    juce::AudioBuffer<float> part(out.getArrayOfWritePointers(),2,pos,juce::jmin(block,events[e+1]-pos));
                    if(allocations)hamlo::test::allocation::begin();p->processBlock(part,midi);if(allocations)count+=hamlo::test::allocation::finish();
                }
            }
            if(allocations)expectEquals(static_cast<int>(count),0);p->setPlayHead(nullptr);return out;
        };
        const auto reference=render(256,true);
        for(int block:{1,64,127,512,4096})expect(hamlo::test::bitExact(render(block,false),reference),"Quick block "+juce::String(block));

        // SIMPLE / ADVANCED (owner 2026-12-01)
        beginTest("SIMPLE: every move starts an audible Note Score; a set MIX stays");
        for(int style=0;style<8;++style)
        {
            auto p=std::make_unique<ModulePluginProcessor>(ModuleKind::Echo);p->setCurrentProgram(0);
            expectWithinAbsoluteError(p->parameterValue("scoreMix"),0.,1e-6);
            p->startMove(style);
            expectEquals(static_cast<int>(p->parameterValue("quickEnabled")),0);expectEquals(static_cast<int>(p->parameterValue("echoMode")),1);
            expectWithinAbsoluteError(p->parameterValue("scoreMix"),.35,1e-4,"a dry MIX opens");
            p->prepareToPlay(48000,256);auto out=input;process(*p,out,0,out.getNumSamples(),127);
            bool finite=true;double difference=0;
            for(int ch=0;ch<2;++ch)for(int i=0;i<out.getNumSamples();++i){finite=finite&&std::isfinite(out.getSample(ch,i));difference+=std::abs(out.getSample(ch,i)-input.getSample(ch,i));}
            expect(finite&&difference>1,juce::String(quickName(style))+" must be audible");
            p->setParameterValue("scoreMix",.6);p->startMove((style+1)%8);expectWithinAbsoluteError(p->parameterValue("scoreMix"),.6,1e-4,"MIX stays");
        }
        beginTest("SIMPLE TIME: FASTER / SLOWER halve and double every echo and the loop, in sync, and undo exactly");
        for(int program:{0,9,42,120,207})
        {
            auto p=std::make_unique<ModulePluginProcessor>(ModuleKind::Echo);p->setCurrentProgram(program);if(program==0)p->startMove(0);
            std::vector<float> before;for(const auto& spec:scoreParameterSpecs())before.push_back(p->valueTreeState().getRawParameterValue(spec.id)->load());
            for(double factor:{.5,2.})
            {
                if(!p->canScaleTime(factor))continue;
                const auto timeOf=[&]{return p->parameterValue("tap1Sync")>.5?p->parameterValue("tap1Sync"):p->parameterValue("tap1Time");};
                const double first=p->parameterValue("tap1On")>.5?timeOf():-1;
                p->scaleTime(factor);
                if(first>=0)expect(std::abs(timeOf()-first)>1e-6,"echo 1 moved, program "+juce::String(program));
                expect(p->canScaleTime(1/factor),"the way back exists, program "+juce::String(program));
                p->scaleTime(1/factor);
                for(size_t i=0;i<before.size();++i)
                {
                    const auto& id=scoreParameterSpecs()[i].id;
                    expectWithinAbsoluteError(p->valueTreeState().getRawParameterValue(id)->load(),before[i],id.endsWith("Time")||id.endsWith("Ms")?1e-3f:0.f,id+" program "+juce::String(program));
                }
            }
        }
        {
            auto p=std::make_unique<ModulePluginProcessor>(ModuleKind::Echo);p->startMove(0);p->setParameterValue("scoreFeedback",0);
            for(int t=1;t<=8;++t)p->setParameterValue("tap"+juce::String(t)+"On",t==1?1:0);
            p->setParameterValue("tap1Sync",8);expect(p->canScaleTime(.5)&&p->canScaleTime(2));p->scaleTime(.5);expectEquals(juce::roundToInt(p->parameterValue("tap1Sync")),5,"1/4 -> 1/8");
            p->setParameterValue("tap1Sync",9);expect(!p->canScaleTime(2),"1/4 D has no 3-beat division");p->scaleTime(2);expectEquals(juce::roundToInt(p->parameterValue("tap1Sync")),9);
            p->setParameterValue("tap1Sync",0);p->setParameterValue("tap1Time",3000);expect(!p->canScaleTime(2),"6000 ms is out of range");p->scaleTime(.5);expectWithinAbsoluteError(p->parameterValue("tap1Time"),1500.,.5);
        }
        beginTest("A 0.2.2 QUICK project becomes its score without changing the running sound");
        for(int style=0;style<8;++style)
        {
            auto p=instance(style),q=instance(style);p->setParameterValue("scoreMix",.7);q->setParameterValue("scoreMix",.7);
            p->prepareToPlay(48000,256);q->prepareToPlay(48000,256);auto a=input,b=input;
            process(*p,a,0,9001,127);process(*q,b,0,9001,127);
            expect(p->retireQuick());expect(!p->retireQuick());expectEquals(static_cast<int>(p->parameterValue("quickEnabled")),0);
            process(*p,a,9001,a.getNumSamples(),127);process(*q,b,9001,b.getNumSamples(),127);
            expect(hamlo::test::bitExact(a,b),quickName(style));
        }
        beginTest("Editor page: new = SIMPLE, saved with the project; older projects open where they were");
        {
            auto p=std::make_unique<ModulePluginProcessor>(ModuleKind::Echo);expectEquals(p->editorPage(),0);
            p->setEditorPage(1);juce::MemoryBlock state;p->getStateInformation(state);
            auto q=std::make_unique<ModulePluginProcessor>(ModuleKind::Echo);q->setStateInformation(state.getData(),static_cast<int>(state.getSize()));expectEquals(q->editorPage(),1);
            for(bool quick:{false,true})
            {
                p->setParameterValue("quickEnabled",quick?1:0);p->getStateInformation(state);
                auto xml=juce::AudioProcessor::getXmlFromBinary(state.getData(),static_cast<int>(state.getSize()));expect(xml!=nullptr);if(xml==nullptr)continue;
                xml->removeAttribute("editorPage");juce::MemoryBlock old;juce::AudioProcessor::copyXmlToBinary(*xml,old);
                auto r=std::make_unique<ModulePluginProcessor>(ModuleKind::Echo);r->setStateInformation(old.getData(),static_cast<int>(old.getSize()));
                expectEquals(r->editorPage(),quick?0:1,quick?"QUICK on -> SIMPLE":"QUICK off -> ADVANCED");
            }
        }
    }
};
QuickTests quickTests;
}
