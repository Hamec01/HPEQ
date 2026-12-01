// R19 (docs/SHAPER_HALFTIME.md): the SHAPER presets - genre "Shaper", after the 200 genre presets. Each one starts from
// the defaults with a clean sequencer (all lanes off), turns on only what its name says and draws its own shapes.
// Checked by ShaperTests ("every SHAPER preset does what its name says") and rendered on owner material (report).
#include "Standalone/ModulePluginProcessor.h"

#include <cmath>

namespace hpeq::standalone
{
namespace
{
using namespace hpeq::shaper;
using P = ModulePluginProcessor;

// rates: 0 1/16, 1 1/8, 2 1/4, 3 1/2, 4 1 bar, 5 2 bars, 6 4 bars, 7 1/8T, 8 1/4T
enum Rate { R16 = 0, R8, R4, R2, Bar, Bars2, Bars4, R8T, R4T };

struct Recipe
{
    P& p;
    Recipe& set(const char* id, double v)
    {
        p.setParameterValue(id, v);
        return *this;
    }
    Recipe& module(int m, int rate, double depth, int curve, const Shape& shape)
    {
        const juce::String k = juce::String("shp") + moduleKey(m);
        p.setParameterValue(k + "On", 1);
        p.setParameterValue(k + "Rate", rate);
        p.setParameterValue(k + "Depth", depth);
        p.setParameterValue(k + "Curve", curve);
        p.setShape(m, shape);
        return *this;
    }
    Recipe& half(int speed, int length, int mode, double smooth, double tape, double mix)
    {
        set("halfOn", 1).set("halfSpeed", speed).set("halfLength", length).set("halfMode", mode);
        return set("halfSmooth", smooth).set("halfTape", tape).set("halfMix", mix);
    }
    Recipe& filter(int type, double low, double high, double res)
    {
        return set("shpFltType", type).set("shpFltLow", low).set("shpFltHigh", high).set("shpFltRes", res);
    }
};

Shape flat(float v)
{
    Shape s {};
    s.fill(v);
    return s;
}

Shape scaled(const Shape& a, float lo, float hi)
{
    Shape s {};
    for (int i = 0; i < kPoints; ++i)
        s[static_cast<size_t>(i)] = lo + (hi - lo) * a[static_cast<size_t>(i)];
    return s;
}

P::ShaperPreset preset(const char* group, const char* name, const char* note, std::function<void(Recipe&)> body)
{
    return { group, name, note, [body](P& p)
             {
                 Recipe r { p };
                 body(r);
             } };
}
} // namespace

const std::vector<ModulePluginProcessor::ShaperPreset>& ModulePluginProcessor::shaperPresets()
{
    static const std::vector<ShaperPreset> list {
        // --- Half-Time ------------------------------------------------------------------------------------------
        preset("Half-Time", "Half-Time Bar Drop", "Each bar plays its first half at half speed, an octave down (tape)",
               [](Recipe& r) { r.half(0, 2, HalfTape, 0.15, 0.0, 1.0); }),
        preset("Half-Time", "Half-Time Clean", "Half speed at the original pitch (grains): vocals, keys, loops",
               [](Recipe& r) { r.half(0, 2, HalfKeepPitch, 0.3, 0.0, 1.0); }),
        preset("Half-Time", "Half-Time Beat Flip", "Every half bar at half speed: a heavier groove from the same beat",
               [](Recipe& r) { r.half(0, 1, HalfTape, 0.15, 0.0, 1.0); }),
        preset("Half-Time", "Tape Half-Time Warm", "Half speed with tape colour: darker, softer, a little wow",
               [](Recipe& r) { r.half(0, 2, HalfTape, 0.6, 0.6, 1.0); }),
        preset("Half-Time", "Quarter-Time Abyss", "Two bars from one beat at quarter speed, two octaves down",
               [](Recipe& r) { r.half(1, 3, HalfTape, 0.5, 0.35, 1.0); }),
        preset("Half-Time", "Eighth-Speed Drone", "Two bars from half a beat at 1/8 speed: a slow dark drone",
               [](Recipe& r) { r.half(2, 3, HalfTape, 0.8, 0.5, 1.0); }),
        preset("Half-Time", "Double-Speed Rush", "The previous bar played twice as fast, twice: a rushed double time",
               [](Recipe& r) { r.half(3, 2, HalfTape, 0.1, 0.0, 1.0); }),
        preset("Half-Time", "Half-Time Blend", "Half speed at the original pitch under the dry track (50 %)",
               [](Recipe& r) { r.half(0, 2, HalfKeepPitch, 0.3, 0.0, 0.5); }),
        preset("Half-Time", "Half-Time Dub Wobble", "Half-time drop with a 1/4 low-pass wobble on top",
               [](Recipe& r)
               {
                   r.half(0, 2, HalfTape, 0.35, 0.2, 1.0);
                   r.filter(LowPassFilter, 250.0, 3500.0, 0.55).module(Filter, R4, 1.0, CurveSmooth, make(MakeSine));
               }),
        // --- Gate / Pump ----------------------------------------------------------------------------------------
        preset("Gate / Pump", "Trance Gate 1/8", "Volume gate: open for the first half of every 1/8",
               [](Recipe& r) { r.module(Volume, Bar, 1.0, CurveStep, make(MakeGate, 8, 1, 0.55f)); }),
        preset("Gate / Pump", "Trance Gate 1/16", "Volume gate: open for the first half of every 1/16",
               [](Recipe& r) { r.module(Volume, Bar, 1.0, CurveStep, make(MakeGate, 16, 1, 0.5f)); }),
        preset("Gate / Pump", "Trance Gate Pattern", "A syncopated 1/16 gate rhythm over one bar",
               [](Recipe& r) { r.module(Volume, Bar, 1.0, CurveStep, fromPattern("1101101011011010", 0.7f)); }),
        preset("Gate / Pump", "Dotted Gate 3/16", "Dotted 1/8 gate: three hits a bar against the beat",
               [](Recipe& r) { r.module(Volume, Bar, 1.0, CurveStep, fromPattern("1001001001001001", 0.8f)); }),
        preset("Gate / Pump", "Gate Shuffle", "A shuffled 1/16 gate (the third of every four closed), 80 % deep",
               [](Recipe& r) { r.module(Volume, Bar, 0.8, CurveStep, fromPattern("1101110111011101", 0.75f)); }),
        preset("Gate / Pump", "Offbeat Chop", "Only the second half of every beat sounds: an offbeat 1/8 chop",
               [](Recipe& r) { r.module(Volume, R4, 1.0, CurveStep, fromPattern("01")); }),
        preset("Gate / Pump", "Sidechain Pump 1/4", "Ducks on every beat and recovers, as a kick sidechain (90 %)",
               [](Recipe& r) { r.module(Volume, R4, 0.9, CurveSmooth, make(MakePump)); }),
        preset("Gate / Pump", "Sidechain Pump Soft", "A gentle beat pump for pads and buses (55 %)",
               [](Recipe& r) { r.module(Volume, R4, 0.55, CurveSmooth, make(MakePump)); }),
        preset("Gate / Pump", "Sidechain Pump 1/8", "A fast 1/8 pump for hats and rolls (70 %)",
               [](Recipe& r) { r.module(Volume, R8, 0.7, CurveSmooth, make(MakePump)); }),
        preset("Gate / Pump", "Bar Swell", "Volume rises from silence over every bar: a reverse-style swell",
               [](Recipe& r) { r.module(Volume, Bar, 1.0, CurveSmooth, make(MakeRampUp)); }),
        // --- Filter ---------------------------------------------------------------------------------------------
        preset("Filter", "Filter Wobble 1/4", "Resonant low pass sweeping 250 Hz - 4 kHz every beat",
               [](Recipe& r) { r.filter(LowPassFilter, 250.0, 4000.0, 0.55).module(Filter, R4, 1.0, CurveSmooth, make(MakeSine)); }),
        preset("Filter", "Filter Wobble 1/8", "Faster resonant low-pass wobble, 300 Hz - 3 kHz every 1/8",
               [](Recipe& r) { r.filter(LowPassFilter, 300.0, 3000.0, 0.6).module(Filter, R8, 1.0, CurveSmooth, make(MakeSine)); }),
        preset("Filter", "Filter Sweep Build", "Low pass opens from 150 Hz to 12 kHz over four bars",
               [](Recipe& r) { r.filter(LowPassFilter, 150.0, 12000.0, 0.35).module(Filter, Bars4, 1.0, CurveLinear, make(MakeRampUp)); }),
        preset("Filter", "High-Pass Drain", "High pass climbs from 20 Hz to 2 kHz over four bars: the low end drains",
               [](Recipe& r) { r.filter(HighPassFilter, 20.0, 2000.0, 0.3).module(Filter, Bars4, 1.0, CurveLinear, make(MakeRampUp)); }),
        preset("Filter", "Band-Pass Talk", "A band pass moving 400 Hz - 2.5 kHz every half bar: a talking filter",
               [](Recipe& r)
               {
                   r.filter(BandPassFilter, 400.0, 2500.0, 0.6).module(Filter, R2, 1.0, CurveSmooth, make(MakeTriangle));
                   r.set("shpOutput", 2.0); // a band pass loses the lows (-5 .. -14 dB); +5 dB peaked +3 dBFS on a hot melody
               }),
        preset("Filter", "Pumping Filter", "Low pass closes on every beat and opens again: a filtered pump",
               [](Recipe& r) { r.filter(LowPassFilter, 300.0, 12000.0, 0.2).module(Filter, R4, 1.0, CurveSmooth, make(MakePump)); }),
        preset("Filter", "Step Filter Sequence", "A random 1/16 step sequence of low-pass cutoffs, 300 Hz - 6 kHz",
               [](Recipe& r) { r.filter(LowPassFilter, 300.0, 6000.0, 0.5).module(Filter, Bar, 1.0, CurveStep, make(MakeRandom, 16, 7)); }),
        // --- Stutter / Glitch -----------------------------------------------------------------------------------
        preset("Stutter / Glitch", "Stutter 1/16 End", "The last beat of every bar repeats its first 1/16",
               [](Recipe& r) { r.set("shpStuSlice", 2).module(Stutter, Bar, 1.0, CurveStep, fromPattern("0000000000001111")); }),
        preset("Stutter / Glitch", "Stutter 1/32 Roll", "The last beat of every bar rolls in 1/32 repeats",
               [](Recipe& r) { r.set("shpStuSlice", 3).module(Stutter, Bar, 1.0, CurveStep, fromPattern("0000000000001111")); }),
        preset("Stutter / Glitch", "Glitch Repeat", "Short 1/16 repeats scattered through the bar",
               [](Recipe& r) { r.set("shpStuSlice", 2).module(Stutter, Bar, 1.0, CurveStep, fromPattern("0011000011001011")); }),
        preset("Stutter / Glitch", "Beat Repeat 1/8", "The last two beats of every 2 bars repeat a 1/8 slice",
               [](Recipe& r) { r.set("shpStuSlice", 1).module(Stutter, Bars2, 1.0, CurveStep, fromPattern("0000000000000011")); }),
        preset("Stutter / Glitch", "Stutter Decay Tail", "1/8 repeats that fade away on the last beat of the bar",
               [](Recipe& r) { r.set("shpStuSlice", 1).set("shpStuDecay", 0.35).module(Stutter, Bar, 1.0, CurveStep, fromPattern("0000000000001111")); }),
        preset("Stutter / Glitch", "Machine Gun 1/64", "Beats 2 and 4 (the snare) buzz in 1/64 repeats",
               [](Recipe& r) { r.set("shpStuSlice", 4).module(Stutter, Bar, 1.0, CurveStep, fromPattern("0000111100001111")); }),
        preset("Stutter / Glitch", "Glitch Gate Combo", "1/16 repeats on beat 4 plus a 1/16 gate on the rest",
               [](Recipe& r)
               {
                   r.set("shpStuSlice", 2).module(Stutter, Bar, 1.0, CurveStep, fromPattern("0000000000001111"));
                   auto gate = make(MakeGate, 16, 1, 0.6f);
                   for (int i = 3 * kPoints / 4; i < kPoints; ++i) // beat 4 open: the repeats are heard whole
                       gate[static_cast<size_t>(i)] = 1.0f;
                   r.module(Volume, Bar, 0.85, CurveStep, gate);
               }),
        preset("Stutter / Glitch", "Stutter Roll Build", "Bar 4 of every 4 rolls in 1/16 repeats under an opening filter",
               [](Recipe& r)
               {
                   r.set("shpStuSlice", 2).module(Stutter, Bars4, 1.0, CurveStep, fromPattern("0000000000001111"));
                   r.filter(LowPassFilter, 400.0, 16000.0, 0.3).module(Filter, Bars4, 1.0, CurveLinear, make(MakeRampUp));
               }),
        // --- Tape / Speed ---------------------------------------------------------------------------------------
        preset("Tape / Speed", "Tape Stop 1 Bar", "Every bar slows to a stop over its last beat",
               [](Recipe& r) { r.module(Tape, Bar, 1.0, CurveSmooth, make(MakeHalfStop)); }),
        preset("Tape / Speed", "Tape Stop End of 4", "The fourth bar of every four slows to a stop",
               [](Recipe& r) { r.module(Tape, Bars4, 1.0, CurveSmooth, make(MakeHalfStop)); }),
        preset("Tape / Speed", "Tape Brake Half Bar", "Beats 2 and 4 brake down to a stop (the hit itself slows)",
               [](Recipe& r)
               {
                   Shape brake {};
                   for (int i = 0; i < kPoints; ++i) // full speed for the first beat, then one beat of braking
                   {
                       const double u = static_cast<double>(i) / kPoints;
                       brake[static_cast<size_t>(i)] = u < 0.5 ? 1.0f : static_cast<float>(std::pow(1.0 - (u - 0.5) / 0.5, 1.3));
                   }
                   r.module(Tape, R2, 1.0, CurveSmooth, brake);
               }),
        preset("Tape / Speed", "Wow Flutter Beat", "The speed sags a little through every beat: a seasick tape",
               [](Recipe& r) { r.module(Tape, R4, 0.08, CurveSmooth, make(MakeSine)); }),
        preset("Tape / Speed", "Record Drag", "The record slows to half speed across two bars, then catches up",
               [](Recipe& r) { r.module(Tape, Bars2, 0.5, CurveSmooth, make(MakeSawDown)); }),
        // --- Lo-Fi / Crush --------------------------------------------------------------------------------------
        preset("Lo-Fi / Crush", "Lo-Fi Crush", "Constant bit and sample-rate reduction with a little drive",
               [](Recipe& r) { r.set("shpCruDrive", 0.3).module(Crush, Bar, 1.0, CurveLinear, flat(0.55f)); }),
        preset("Lo-Fi / Crush", "Crush Ramp", "The crush grows through every bar, clean at the downbeat",
               [](Recipe& r) { r.set("shpCruDrive", 0.4).module(Crush, Bar, 1.0, CurveLinear, make(MakeSawUp)); }),
        preset("Lo-Fi / Crush", "Bitcrush Gate 1/16", "Every other 1/16 is crushed hard",
               [](Recipe& r) { r.set("shpCruDrive", 0.5).module(Crush, Bar, 1.0, CurveStep, scaled(fromPattern("01"), 0.0f, 0.8f)); }),
        preset("Lo-Fi / Crush", "Lo-Fi Radio", "A small band-limited speaker with crush: 500 Hz - 3 kHz",
               [](Recipe& r)
               {
                   r.set("shpCruDrive", 0.5).module(Crush, Bar, 1.0, CurveLinear, flat(0.4f));
                   r.filter(BandPassFilter, 500.0, 3000.0, 0.25).module(Filter, Bar, 1.0, CurveLinear, flat(0.5f));
                   r.set("shpOutput", 5.0);
               }),
        preset("Lo-Fi / Crush", "Dirty Pump", "Crushed on every beat, cleaner as the pump recovers",
               [](Recipe& r)
               {
                   r.set("shpCruDrive", 0.6).module(Crush, R4, 1.0, CurveSmooth, inverted(make(MakePump)));
                   r.module(Volume, R4, 0.6, CurveSmooth, make(MakePump));
               }),
        // --- Space / Pan ----------------------------------------------------------------------------------------
        preset("Space / Pan", "Auto Pan 1/2", "A smooth left-right sweep every half bar (80 %)",
               [](Recipe& r) { r.module(Pan, R2, 0.8, CurveSmooth, make(MakeSine)); }),
        preset("Space / Pan", "Auto Pan 1/16 Ping", "Hard left and right on alternate 1/16 (70 %)",
               [](Recipe& r) { r.module(Pan, R8, 0.7, CurveStep, fromPattern("10")); }),
        preset("Space / Pan", "Pan Swirl Triplet", "A left-right swirl every triplet quarter",
               [](Recipe& r) { r.module(Pan, R4T, 0.9, CurveSmooth, make(MakeSine)); }),
        preset("Space / Pan", "Width Breath", "The stereo image narrows and widens over every bar",
               [](Recipe& r) { r.module(Width, Bar, 1.0, CurveSmooth, make(MakeSine)); }),
        preset("Space / Pan", "Mono to Wide", "Every bar opens from mono to double width",
               [](Recipe& r) { r.module(Width, Bar, 1.0, CurveLinear, make(MakeSawUp)); }),
        preset("Space / Pan", "Stereo Pump", "Mono on every beat, wide as it recovers",
               [](Recipe& r) { r.module(Width, R4, 1.0, CurveSmooth, make(MakePump)); }),
        preset("Space / Pan", "Wide Gate Stereo", "A 1/8 gate with alternate 1/8 thrown left and right",
               [](Recipe& r)
               {
                   r.module(Volume, Bar, 1.0, CurveStep, make(MakeGate, 8, 1, 0.6f));
                   r.module(Pan, R4, 0.75, CurveStep, fromPattern("10"));
               }),
    };
    return list;
}
} // namespace hpeq::standalone
