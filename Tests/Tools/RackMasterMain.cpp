// HPEQ_RackMaster: calibrates and checks the HamloRack mastering bank (owner 2026-12-01).
//   HPEQ_RackMaster calibrate <master.json> <report.md> <premaster.wav>...
// Every reference is read at its own rate, 20 s from its middle, and normalized to -18 LUFS integrated (a typical
// premaster level). For each preset only the LOUDNESS (thresholdDb) of the RedWall in its final "Ceiling" layer is
// searched (secant) so the mean integrated loudness over the references lands on the preset's target_lufs. Nothing else is
// fitted. Presets whose characters contain "check" (monitor / listening tools) keep their authored LOUDNESS.
// The report lists the reached loudness, the true peak against the preset's ceiling and the limiter's need.
#include "Rack/RackPresets.h"
#include "Plugin/FxPluginProcessor.h"
#include "Analysis/LoudnessMeter.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>
#include <cmath>

namespace
{
struct Clip {juce::AudioBuffer<float> audio;double rate=48000;juce::String name;};
struct Head:juce::AudioPlayHead
{
    long long sample=0;double bpm=120,rate=48000;
    juce::Optional<PositionInfo> getPosition() const override
    {PositionInfo p;p.setBpm(bpm);p.setTimeInSamples(sample);p.setPpqPosition(static_cast<double>(sample)*bpm/(60*rate));p.setIsPlaying(true);return p;}
};
struct Measure {double lufs=-120,truePeak=-120;};
Measure measure(const juce::AudioBuffer<float>& x,double rate)
{
    hpeq::LoudnessMeter meter;meter.prepare(rate,true);meter.process(x.getArrayOfReadPointers(),2,x.getNumSamples());
    return {meter.integratedLufs(),meter.truePeakDbtp()};
}
Clip load(const juce::File& file)
{
    juce::AudioFormatManager formats;formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if(!reader)throw std::runtime_error("Cannot read "+file.getFullPathName().toStdString());
    Clip c;c.rate=reader->sampleRate;c.name=file.getFileNameWithoutExtension();
    const auto length=static_cast<int>(std::min<juce::int64>(reader->lengthInSamples,static_cast<juce::int64>(20*c.rate)));
    const auto start=std::max<juce::int64>(0,reader->lengthInSamples/2-length/2);
    c.audio.setSize(2,length);reader->read(&c.audio,0,length,start,true,true);
    if(reader->numChannels==1)c.audio.copyFrom(1,0,c.audio,0,0,length);
    const auto m=measure(c.audio,c.rate);c.audio.applyGain(static_cast<float>(std::pow(10.,(-18-m.lufs)/20)));
    return c;
}
juce::AudioBuffer<float> render(const hpeq::FxProjectState& p,const Clip& clip,double bpm)
{
    auto processor=std::make_unique<hpeq::FxPluginProcessor>();
    if(!processor->setProject(p))throw std::runtime_error("project rejected");
    processor->prepareToPlay(clip.rate,512);Head head;head.bpm=bpm;head.rate=clip.rate;processor->setPlayHead(&head);
    const int latency=processor->getLatencySamples(),n=clip.audio.getNumSamples();
    juce::AudioBuffer<float> out(2,n+latency);out.clear();juce::MidiBuffer midi;juce::AudioBuffer<float> block(2,512);
    for(int start=0;start<n+latency;start+=512)
    {
        const int len=std::min(512,n+latency-start);block.setSize(2,len,false,false,true);block.clear();
        for(int c=0;c<2;++c)if(start<n)block.copyFrom(c,0,clip.audio,c,start,std::min(len,n-start));
        head.sample=start;processor->processBlock(block,midi);
        for(int c=0;c<2;++c)out.copyFrom(c,start,block,c,0,len);
    }
    processor->setPlayHead(nullptr);
    juce::AudioBuffer<float> aligned(2,n);for(int c=0;c<2;++c)aligned.copyFrom(c,0,out,c,latency,n);
    return aligned;
}
hpeq::FxSlotState* ceilingSlot(hpeq::FxProjectState& p)
{
    for(int i=hpeq::kNumLayers-1;i>=0;--i)
    {
        auto& l=p.layers[static_cast<size_t>(i)];
        if(l.enabled&&l.name=="Ceiling"&&!l.mixChain.empty()&&l.mixChain.back().type==hpeq::FxType::Limiter)return &l.mixChain.back();
    }
    return nullptr;
}
juce::var* findCeiling(juce::var& preset)
{
    auto* layers=preset["layers"].getArray();if(!layers||layers->isEmpty())return nullptr;
    auto& last=layers->getReference(layers->size()-1);if(last["name"].toString()!="Ceiling")return nullptr;
    auto* chain=last["chain"].getArray();if(!chain||chain->isEmpty())return nullptr;
    return &chain->getReference(chain->size()-1);
}
}

int main(int argc,char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if(argc<5||juce::String(argv[1])!="calibrate"){std::cerr<<"HPEQ_RackMaster calibrate <master.json> <report.md> <premaster.wav>...\n";return 2;}
    const juce::File bankFile(juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]));
    const juce::File reportFile(juce::File::getCurrentWorkingDirectory().getChildFile(argv[3]));
    auto bank=juce::JSON::parse(bankFile);
    if(bank["format"].toString()!="HamloRackMaster"){std::cerr<<"not a HamloRackMaster bank\n";return 2;}
    std::vector<Clip> clips;
    for(int i=4;i<argc;++i)clips.push_back(load(juce::File::getCurrentWorkingDirectory().getChildFile(argv[i])));
    juce::String report="# HamloRack mastering bank: calibration\n\nReferences, 20 s each from the middle, normalized to -18 LUFS:\n\n";
    for(const auto& c:clips)report<<"- "<<c.name<<" ("<<juce::String(c.rate,0)<<" Hz)\n";
    report<<"\nOnly the final RedWall LOUDNESS is fitted (secant search, mean integrated loudness over the references). "
            "TP = the highest true peak over the references.\n\n| id | preset | target LUFS | reached | LOUDNESS dB | TP dBTP | ceiling | result |\n|---|---|---|---|---|---|---|---|\n";
    int ok=0,count=0;
    for(auto& preset:*bank["presets"].getArray())
    {
        ++count;
        const double target=preset["target_lufs"],ceilingDb=preset["ceiling_dbtp"];
        bool check=false;if(auto* words=preset["characters"].getArray())for(const auto& w:*words)check=check||w.toString()=="check";
        auto* ceiling=findCeiling(preset);
        hpeq::rack::Recipe recipe{preset["id"],preset["bank"],preset["category"],preset["name"],preset["intent"],preset["reject_if"],preset["bpm"],preset};
        const auto evaluate=[&](double threshold,double& lufs,double& peak)
        {
            if(ceiling)ceiling->getDynamicObject()->getProperty("parameters").getDynamicObject()->setProperty("thresholdDb",threshold);
            recipe.data=preset;hpeq::FxProjectState p;juce::String error;
            if(!hpeq::rack::makeProject(recipe,p,error))throw std::runtime_error((recipe.id+": "+error).toStdString());
            double sum=0;peak=-120;
            for(const auto& c:clips){const auto m=measure(render(p,c,recipe.bpm),c.rate);sum+=m.lufs;peak=std::max(peak,m.truePeak);}
            lufs=sum/static_cast<double>(clips.size());
        };
        double threshold=ceiling?static_cast<double>((*ceiling)["parameters"]["thresholdDb"]):-4,lufs=0,peak=0;
        try
        {
            if(!check&&ceiling)
            {
                // secant on LOUDNESS (more negative = louder; about 1 LU per dB until the limiter saturates)
                double t0=threshold,l0=0;evaluate(t0,l0,peak);
                double t1=juce::jlimit(-30.,0.,t0-(target-l0)),l1=0;evaluate(t1,l1,peak);
                for(int step=0;step<4&&std::abs(l1-target)>.2;++step)
                {
                    const double slope=std::abs(l1-l0)>1e-3?(t1-t0)/(l1-l0):-1.;
                    const double t2=juce::jlimit(-30.,0.,t1+slope*(target-l1));
                    if(std::abs(t2-t1)<.05)break;
                    t0=t1;l0=l1;t1=t2;evaluate(t1,l1,peak);
                }
                threshold=std::round(t1*10)/10;
            }
            evaluate(threshold,lufs,peak);
        }
        catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
        const bool reached=check||std::abs(lufs-target)<=.75;
        const bool safe=peak<=ceilingDb+.3;
        const bool pass=reached&&safe;ok+=pass?1:0;
        report<<"| "<<recipe.id<<" | "<<recipe.name<<" | "<<juce::String(target,1)<<" | "<<juce::String(lufs,1)<<" | "
              <<juce::String(threshold,1)<<" | "<<juce::String(peak,2)<<" | "<<juce::String(ceilingDb,1)<<" | "
              <<(check?"check tool, not fitted":pass?"pass":!reached?"target not reached":"over ceiling")<<" |\n";
        std::cout<<recipe.id<<" "<<recipe.name<<" target "<<target<<" reached "<<lufs<<" loudness "<<threshold<<" tp "<<peak<<"\n";
    }
    report<<"\n"<<ok<<" / "<<count<<" pass (target within 0.75 LU, true peak within 0.3 dB of the ceiling).\n";
    bank.getDynamicObject()->setProperty("calibrated",true);
    bankFile.replaceWithText(juce::JSON::toString(bank,false)+"\n");
    reportFile.replaceWithText(report);
    std::cout<<ok<<" / "<<count<<" pass\n";
    return 0;
}
