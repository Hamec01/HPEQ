#include "UI/HamloRevolutionShaperPage.h"

#include <array>
#include <cmath>

#include "Standalone/ModulePluginProcessor.h"
#include "UI/BlackSteel.h"

namespace hpeq::ui
{
namespace
{
namespace sh = hpeq::shaper;
using namespace hpeq::ui::steel;

constexpr float kW = 1180.0f, kH = 1080.0f;
constexpr float kPi = juce::MathConstants<float>::pi;

const juce::Rectangle<float> kSimpleButton { 800.0f, 28.0f, 160.0f, 44.0f }, kAdvancedButton { 980.0f, 28.0f, 160.0f, 44.0f };
const juce::Rectangle<float> kHalfOn { 60.0f, 200.0f, 110.0f, 44.0f };
juce::Rectangle<float> speedRect(int i) { return { 200.0f + 78.0f * static_cast<float>(i), 200.0f, 70.0f, 44.0f }; }
juce::Rectangle<float> lengthRect(int i) { return { 540.0f + 92.0f * static_cast<float>(i), 200.0f, 84.0f, 44.0f }; }
juce::Rectangle<float> modeRect(int i) { return i == 0 ? juce::Rectangle<float> { 920.0f, 200.0f, 100.0f, 44.0f } : juce::Rectangle<float> { 1026.0f, 200.0f, 124.0f, 44.0f }; }
const juce::Rectangle<float> kHalfLcd { 620.0f, 286.0f, 530.0f, 100.0f };
juce::Rectangle<float> tabRect(int i) { return { 50.0f + 155.0f * static_cast<float>(i), 440.0f, 145.0f, 44.0f }; }
const juce::Rectangle<float> kModuleOn { 60.0f, 500.0f, 110.0f, 40.0f };
juce::Rectangle<float> rateRect(int i) { return { 190.0f + 70.0f * static_cast<float>(i), 500.0f, 64.0f, 40.0f }; }
juce::Rectangle<float> curveRect(int i) { return { 840.0f + 104.0f * static_cast<float>(i), 500.0f, 98.0f, 40.0f }; }
const juce::Rectangle<float> kBezel { 46.0f, 552.0f, 1088.0f, 308.0f }, kScreen { 62.0f, 562.0f, 1056.0f, 284.0f };
constexpr int kMakerButtons = 13; // the makers (FLAT last) and INVERT
const int kMakerOrder[kMakerButtons - 1] { sh::MakeSine, sh::MakeTriangle, sh::MakeSawUp, sh::MakeSawDown, sh::MakeSquare, sh::MakePump,
                                           sh::MakeGate, sh::MakeRandom, sh::MakeRampUp, sh::MakeRampDown, sh::MakeHalfStop, sh::MakeFlat };
juce::Rectangle<float> makerRect(int i) { return { 50.0f + 83.0f * static_cast<float>(i), 872.0f, 77.0f, 36.0f }; }
constexpr int kGrids = 5;
const int kGridCells[kGrids] { 0, 4, 8, 16, 32 };
juce::Rectangle<float> gridRect(int i) { return { 130.0f + 62.0f * static_cast<float>(i), 926.0f, 56.0f, 34.0f }; }
juce::Rectangle<float> optionRect(int i) { return { 130.0f + 62.0f * static_cast<float>(i), 986.0f, 56.0f, 34.0f }; }
constexpr int kKnobs = 9;

const char* const kSpeedNames[sh::kSpeeds] { "1/2", "1/4", "1/8", "2X" };
const char* const kLengthNames[sh::kLengths] { "1/4", "1/2", "1 BAR", "2 BARS" };
const char* const kCurveNames[sh::kCurves] { "STEP", "LINEAR", "SMOOTH" };
const char* const kTypeNames[sh::kFilterTypes] { "LP", "HP", "BP" };
const char* const kSliceNames[sh::kSlices] { "1/4", "1/8", "1/16", "1/32", "1/64" };
const juce::Colour kInk[sh::kModules] { juce::Colour(0xff6dff9a), juce::Colour(0xff8fd8ff), juce::Colour(0xffffb347), juce::Colour(0xffb58cff),
                                        juce::Colour(0xffff7a7a), juce::Colour(0xffffe066), juce::Colour(0xff6fe3c1) };

juce::String moduleId(int m, const char* suffix) { return juce::String("shp") + sh::moduleKey(m) + suffix; }
} // namespace

HamloRevolutionShaperPage::HamloRevolutionShaperPage(standalone::ModulePluginProcessor& p) : processor(p)
{
    setOpaque(true);
}

juce::Rectangle<float> HamloRevolutionShaperPage::screenArea() { return kScreen; }

double HamloRevolutionShaperPage::value(const juce::String& id) const { return processor.parameterValue(id); }

void HamloRevolutionShaperPage::setChoice(const juce::String& id, int v)
{
    if (auto* prm = processor.parameter(id))
    {
        prm->beginChangeGesture();
        processor.setParameterValue(id, v);
        prm->endChangeGesture();
    }
    repaint();
}

void HamloRevolutionShaperPage::selectModule(int m)
{
    module = juce::jlimit(0, sh::kModules - 1, m);
    repaint();
}

void HamloRevolutionShaperPage::setGrid(int cells)
{
    grid = cells;
    repaint();
}

juce::String HamloRevolutionShaperPage::knobId(int knob) const
{
    switch (knob)
    {
        case 0: return moduleId(module, "Depth");
        case 1: return module == sh::Filter ? "shpFltLow" : module == sh::Crush ? "shpCruDrive" : module == sh::Stutter ? "shpStuDecay" : juce::String();
        case 2: return module == sh::Filter ? "shpFltHigh" : juce::String();
        case 3: return module == sh::Filter ? "shpFltRes" : juce::String();
        case 4: return "shpMix";
        case 5: return "shpOutput";
        case 6: return "halfSmooth";
        case 7: return "halfTape";
        case 8: return "halfMix";
        default: return {};
    }
}

juce::Point<float> HamloRevolutionShaperPage::knobCentre(int knob) const
{
    static constexpr float xs[kKnobs] { 520.0f, 640.0f, 760.0f, 880.0f, 1000.0f, 1110.0f, 160.0f, 330.0f, 500.0f };
    return { xs[knob], knob < 6 ? 1010.0f : 330.0f };
}

float HamloRevolutionShaperPage::knobScale(int knob) const { return knob < 6 ? 0.5f : 0.62f; }

int HamloRevolutionShaperPage::knobAt(juce::Point<float> d) const
{
    for (int k = 0; k < kKnobs; ++k)
        if (knobId(k).isNotEmpty() && d.getDistanceFrom(knobCentre(k)) <= 62.0f * knobScale(k))
            return k;
    return -1;
}

juce::Point<float> HamloRevolutionShaperPage::toDesign(juce::Point<float> p) const { return (p - offset) / scale; }

void HamloRevolutionShaperPage::resized()
{
    scale = juce::jmin(static_cast<float>(getWidth()) / kW, static_cast<float>(getHeight()) / kH);
    offset = { (static_cast<float>(getWidth()) - kW * scale) * 0.5f, (static_cast<float>(getHeight()) - kH * scale) * 0.5f };
    staticLayer = {};
    if (getWidth() > 0 && getHeight() > 0)
    {
        staticLayer = juce::Image(juce::Image::ARGB, getWidth(), getHeight(), true);
        juce::Graphics g(staticLayer);
        g.fillAll(juce::Colours::black);
        g.addTransform(juce::AffineTransform::scale(scale).translated(offset));
        drawStatic(g);
    }
}

void HamloRevolutionShaperPage::drawStatic(juce::Graphics& g) const
{
    panel(g, kW, kH, 23);
    engraved(g, "REVOLUTION", { 420.0f, 30.0f, 360.0f, 44.0f }, 30.0f);
    engraved(g, "HALF-TIME  /  SHAPER", { 400.0f, 78.0f, 400.0f, 24.0f }, 15.0f, stencilDim);
    engraved(g, "HALF-TIME", { 60.0f, 170.0f, 200.0f, 22.0f }, 14.0f, stencil, juce::Justification::centredLeft);
    engraved(g, "SPEED", { 200.0f, 176.0f, 300.0f, 20.0f }, 12.0f, stencil, juce::Justification::centredLeft);
    engraved(g, "LENGTH", { 540.0f, 176.0f, 300.0f, 20.0f }, 12.0f, stencil, juce::Justification::centredLeft);
    engraved(g, "MODE", { 920.0f, 176.0f, 200.0f, 20.0f }, 12.0f, stencil, juce::Justification::centredLeft);
    lcdWindow(g, kHalfLcd);
    engraved(g, "SHAPER", { 60.0f, 412.0f, 200.0f, 22.0f }, 14.0f, stencil, juce::Justification::centredLeft);
    crtBezel(g, kBezel, kScreen, {}, kBezel.getBottom());
    engraved(g, "GRID", { 60.0f, 926.0f, 66.0f, 34.0f }, 12.0f, stencil, juce::Justification::centredLeft);
    for (const float y : { 160.0f, 400.0f, 916.0f })
    {
        g.setColour(juce::Colours::black);
        g.drawHorizontalLine(juce::roundToInt(y), 20.0f, kW - 20.0f);
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        g.drawHorizontalLine(juce::roundToInt(y) - 1, 20.0f, kW - 20.0f);
    }
}

void HamloRevolutionShaperPage::paint(juce::Graphics& g)
{
    if (staticLayer.isValid())
        g.drawImageAt(staticLayer, 0, 0);
    g.addTransform(juce::AffineTransform::scale(scale).translated(offset));
    crtButton(g, kSimpleButton, "SIMPLE", false);
    crtButton(g, kAdvancedButton, "ADVANCED", false);

    // HALF-TIME
    const bool halfOn = value("halfOn") > 0.5;
    const int speed = juce::roundToInt(value("halfSpeed")), length = juce::roundToInt(value("halfLength")), mode = juce::roundToInt(value("halfMode"));
    crtButton(g, kHalfOn, halfOn ? "ON" : "OFF", halfOn);
    for (int i = 0; i < sh::kSpeeds; ++i)
        crtButton(g, speedRect(i), kSpeedNames[i], speed == i);
    for (int i = 0; i < sh::kLengths; ++i)
        crtButton(g, lengthRect(i), kLengthNames[i], length == i);
    crtButton(g, modeRect(0), "TAPE", mode == 0);
    crtButton(g, modeRect(1), "KEEP PITCH", mode == 1);
    {
        const double rate = sh::speedRate(speed), q = sh::lengthQ(length);
        juce::String line1 = halfOn ? "ON: " : "OFF: ";
        line1 << kLengthNames[length] << " CYCLE AT " << kSpeedNames[speed];
        juce::String line2;
        if (rate < 1.0)
        {
            const double heard = q * rate; // quarter notes of the cycle that are heard
            line2 << "PLAYS ITS FIRST " << (heard >= 1.0 ? juce::String(heard, 0) + (heard == 1.0 ? " BEAT" : " BEATS") : "1/" + juce::String(juce::roundToInt(1.0 / heard)) + " BEAT")
                  << (mode == 0 ? ", PITCH DOWN" : ", PITCH KEPT");
        }
        else
            line2 << "THE PREVIOUS CYCLE TWICE, DOUBLE SPEED";
        const auto top = kHalfLcd.withHeight(36.0f).translated(0.0f, 6.0f);
        lcdText(g, top.reduced(10.0f, 0.0f), line1, 14.0f, juce::Justification::centredLeft);
        lcdText(g, top.translated(0.0f, 28.0f).reduced(10.0f, 0.0f), line2, 12.0f, juce::Justification::centredLeft);
        const juce::Rectangle<float> bar { kHalfLcd.getX() + 12.0f, kHalfLcd.getBottom() - 24.0f, kHalfLcd.getWidth() - 24.0f, 10.0f };
        g.setColour(juce::Colour(0x60ffb020));
        g.drawRect(bar, 1.0f);
        if (halfOn && processor.shaperEngine() != nullptr)
        {
            g.setColour(juce::Colour(0xd0ffb020));
            g.fillRect(bar.withWidth(bar.getWidth() * static_cast<float>(juce::jlimit(0.0, 1.0, processor.shaperEngine()->halfPhase()))));
        }
    }

    // module tabs, ON, RATE, CURVE
    for (int m = 0; m < sh::kModules; ++m)
    {
        const auto r = tabRect(m);
        crtButton(g, r, sh::moduleName(m), m == module);
        lamp(g, { r.getRight() - 12.0f, r.getY() + 10.0f }, value(moduleId(m, "On")) > 0.5, 0.28f, kInk[m]);
    }
    const bool on = value(moduleId(module, "On")) > 0.5;
    crtButton(g, kModuleOn, on ? "ON" : "OFF", on);
    const int rate = juce::roundToInt(value(moduleId(module, "Rate"))), curve = juce::roundToInt(value(moduleId(module, "Curve")));
    for (int i = 0; i < sh::kRates; ++i)
        crtButton(g, rateRect(i), sh::rateName(i), rate == i);
    for (int i = 0; i < sh::kCurves; ++i)
        crtButton(g, curveRect(i), kCurveNames[i], curve == i);

    // the drawing screen
    {
        crtBegin(g, kScreen);
        const auto ink = kInk[module];
        const int cells = grid > 0 ? grid : 16;
        g.setColour(phosphorDim.withAlpha(0.35f));
        for (int c = 1; c < cells; ++c)
        {
            const float x = kScreen.getX() + kScreen.getWidth() * static_cast<float>(c) / static_cast<float>(cells);
            g.drawVerticalLine(juce::roundToInt(x), kScreen.getY(), kScreen.getBottom());
        }
        for (int h = 1; h < 4; ++h)
            g.drawHorizontalLine(juce::roundToInt(kScreen.getY() + kScreen.getHeight() * static_cast<float>(h) / 4.0f), kScreen.getX(), kScreen.getRight());
        const auto shape = processor.getShape(module);
        juce::Path line, area;
        constexpr int kDraw = 512;
        std::array<juce::Point<float>, kDraw + 1> pts {};
        for (int i = 0; i <= kDraw; ++i)
        {
            const double ph = static_cast<double>(i) / kDraw;
            const float v = sh::valueAt(shape, std::min(ph, 0.999999), curve);
            pts[static_cast<size_t>(i)] = { kScreen.getX() + 2.0f + (kScreen.getWidth() - 4.0f) * static_cast<float>(ph), kScreen.getBottom() - 6.0f - (kScreen.getHeight() - 12.0f) * v };
        }
        // only the points where the line bends (a flat run of a STEP shape is one segment; the CRT vignette dims the
        // corners, the line is drawn 2 px inside the glass)
        line.startNewSubPath(pts[0]);
        area.startNewSubPath(pts[0].x, kScreen.getBottom());
        area.lineTo(pts[0]);
        for (int i = 1; i <= kDraw; ++i)
        {
            const auto& a = pts[static_cast<size_t>(i - 1)];
            const auto& b = pts[static_cast<size_t>(i)];
            const bool last = i == kDraw;
            const bool bend = last || std::abs((b.y - a.y) - (pts[static_cast<size_t>(i + 1)].y - b.y)) > 0.01f;
            if (bend)
            {
                line.lineTo(b);
                area.lineTo(b);
            }
        }
        area.lineTo(kScreen.getRight(), kScreen.getBottom());
        area.closeSubPath();
        g.setColour(ink.withAlpha(on ? 0.16f : 0.07f));
        g.fillPath(area);
        glow(g, line, on ? ink : ink.withAlpha(0.45f), 2.2f, on ? 1.0f : 0.5f);
        if (on && processor.shaperEngine() != nullptr)
        {
            const float x = kScreen.getX() + kScreen.getWidth() * static_cast<float>(processor.shaperEngine()->phase(module));
            g.setColour(juce::Colours::white.withAlpha(0.55f));
            g.drawVerticalLine(juce::roundToInt(x), kScreen.getY(), kScreen.getBottom());
        }
        juce::String caption = sh::moduleName(module);
        caption << "  " << sh::rateName(rate) << "  " << kCurveNames[curve];
        if (!on)
            caption << "  (OFF)";
        crtText(g, caption, kScreen.reduced(10.0f, 6.0f).withHeight(20.0f), 13.0f, juce::Justification::topLeft);
        crtText(g, "LEFT: DRAW   RIGHT: ERASE", kScreen.reduced(10.0f, 6.0f).withHeight(20.0f), 11.0f, juce::Justification::topRight, 0.5f);
        crtEnd(g, kScreen);
    }

    // makers, grid, the module's options
    for (int i = 0; i < kMakerButtons; ++i)
        crtButton(g, makerRect(i), i < kMakerButtons - 1 ? sh::makerName(kMakerOrder[i]) : "INVERT", false);
    for (int i = 0; i < kGrids; ++i)
        crtButton(g, gridRect(i), kGridCells[i] == 0 ? juce::String("FREE") : juce::String(kGridCells[i]), grid == kGridCells[i]);
    if (module == sh::Filter)
    {
        engraved(g, "TYPE", { 60.0f, 986.0f, 66.0f, 34.0f }, 12.0f, stencil, juce::Justification::centredLeft);
        const int type = juce::roundToInt(value("shpFltType"));
        for (int i = 0; i < sh::kFilterTypes; ++i)
            crtButton(g, optionRect(i), kTypeNames[i], type == i);
    }
    else if (module == sh::Stutter)
    {
        engraved(g, "SLICE", { 60.0f, 986.0f, 66.0f, 34.0f }, 12.0f, stencil, juce::Justification::centredLeft);
        const int slice = juce::roundToInt(value("shpStuSlice"));
        for (int i = 0; i < sh::kSlices; ++i)
            crtButton(g, optionRect(i), kSliceNames[i], slice == i);
    }

    // knobs
    for (int k = 0; k < kKnobs; ++k)
    {
        const auto id = knobId(k);
        if (id.isEmpty())
            continue;
        auto* prm = processor.parameter(id);
        if (prm == nullptr)
            continue;
        const auto c = knobCentre(k);
        const float s = knobScale(k);
        steel::knobScale(g, c, s);
        const float v = prm->getValue();
        brassKnob(g, c, (-135.0f + v * 270.0f) * kPi / 180.0f, s, 1.0f, k == 4 || k == 8 ? KnobAsset::AluminumBrassInsert : KnobAsset::LatheSteelRust);
        juce::String label = k == 0 ? "DEPTH" : k == 4 ? "MIX" : k == 5 ? "OUTPUT" : k == 6 ? "SMOOTH" : k == 7 ? "TAPE" : k == 8 ? "MIX"
                           : id == "shpFltLow" ? "LOW" : id == "shpFltHigh" ? "HIGH" : id == "shpFltRes" ? "RESO" : id == "shpCruDrive" ? "DRIVE" : "DECAY";
        engraved(g, label, { c.x - 60.0f, c.y - s * 60.0f - 28.0f, 120.0f, 18.0f }, 12.0f);
        juce::String text;
        if (id == "shpFltLow" || id == "shpFltHigh")
        {
            const double hz = processor.parameterValue(id);
            text = hz >= 1000.0 ? juce::String(hz / 1000.0, 1) + " kHz" : juce::String(juce::roundToInt(hz)) + " Hz";
        }
        else if (id == "shpOutput")
            text = juce::String(processor.parameterValue(id), 1) + " dB";
        else
            text = juce::String(juce::roundToInt(100.0 * processor.parameterValue(id))) + " %";
        engraved(g, text, { c.x - 60.0f, c.y + s * 60.0f + 4.0f, 120.0f, 18.0f }, 12.0f, stencilDim);
    }
}

juce::String HamloRevolutionShaperPage::helpKeyAt(juce::Point<float> local) const
{
    const auto d = toDesign(local);
    if (kSimpleButton.contains(d)) return "simplePage";
    if (kAdvancedButton.contains(d)) return "advancedPage";
    if (kHalfOn.contains(d) || kHalfLcd.contains(d)) return "halfOn";
    for (int i = 0; i < sh::kSpeeds; ++i) if (speedRect(i).contains(d)) return "halfSpeed";
    for (int i = 0; i < sh::kLengths; ++i) if (lengthRect(i).contains(d)) return "halfLength";
    for (int i = 0; i < 2; ++i) if (modeRect(i).contains(d)) return "halfMode";
    for (int m = 0; m < sh::kModules; ++m) if (tabRect(m).contains(d)) return "shpTab";
    if (kModuleOn.contains(d)) return "shpOn";
    for (int i = 0; i < sh::kRates; ++i) if (rateRect(i).contains(d)) return "shpRate";
    for (int i = 0; i < sh::kCurves; ++i) if (curveRect(i).contains(d)) return "shpCurve";
    if (kScreen.contains(d)) return "shpScreen";
    for (int i = 0; i < kMakerButtons; ++i) if (makerRect(i).contains(d)) return "shpMaker";
    for (int i = 0; i < kGrids; ++i) if (gridRect(i).contains(d)) return "shpGrid";
    for (int i = 0; i < 5; ++i) if (optionRect(i).contains(d)) return module == sh::Filter ? "shpFltType" : "shpStuSlice";
    if (const int k = knobAt(d); k >= 0) return knobId(k);
    return {};
}

juce::String HamloRevolutionShaperPage::getTooltip()
{
    const auto key = helpKeyAt(getMouseXYRelative().toFloat());
    static const std::pair<const char*, const char*> help[] {
        { "simplePage", "Back to the SIMPLE page (the genre generator). HALF-TIME and SHAPER keep running." },
        { "advancedPage", "The ADVANCED step sequencer. HALF-TIME and SHAPER keep running after it." },
        { "halfOn", "HALF-TIME: every cycle plays its own start slower, synced to the host's bars. The screen says what is heard." },
        { "halfSpeed", "1/2, 1/4, 1/8: how much slower the cycle plays. 2X plays the previous cycle twice at double speed." },
        { "halfLength", "The cycle, on the host's grid: 1/4, 1/2, 1 bar or 2 bars. Half-time of 1 bar plays beats 1-2 over the whole bar." },
        { "halfMode", "TAPE changes speed and pitch together (an octave down at 1/2). KEEP PITCH stretches with grains at the original pitch." },
        { "halfSmooth", "SMOOTH: the crossfade where a cycle starts again (1 ms .. a quarter of the cycle). Higher = no clicks, softer restarts." },
        { "halfTape", "TAPE: tape colour on the half-time signal - a gentle low pass, soft saturation and slow wow." },
        { "halfMix", "HALF-TIME MIX: the slowed signal against the original (100 % = only the half-time)." },
        { "shpTab", "Choose a SHAPER module to edit. The lamp shows the modules that are on. Order: TAPE, STUTTER, FILTER, CRUSH, VOLUME, PAN, WIDTH." },
        { "shpOn", "Turn the selected module on or off." },
        { "shpRate", "How long the drawn shape lasts before it repeats, synced to the host (1/16 .. 4 bars, triplets)." },
        { "shpCurve", "STEP holds each point (gates), LINEAR draws straight lines, SMOOTH rounds them (wobbles, pumps)." },
        { "shpScreen", "Draw the shape: left button draws, right button erases. GRID fills whole cells; FREE draws point by point. Top = full effect." },
        { "shpMaker", "Fill the shape with a ready curve (GATE uses the GRID's cells). INVERT flips it upside down." },
        { "shpGrid", "The drawing grid: whole cells (4, 8, 16, 32 per cycle) or FREE." },
        { "shpFltType", "FILTER type: low pass, high pass or band pass." },
        { "shpStuSlice", "STUTTER: the length of the slice that repeats while the shape is high (above half)." },
        { "shpVolDepth", "VOLUME DEPTH: how far the shape pulls the level down (100 % = silence at the bottom)." },
        { "shpFltDepth", "FILTER DEPTH: filtered against dry." },
        { "shpPanDepth", "PAN DEPTH: how far left / right the shape pans." },
        { "shpWidDepth", "WIDTH DEPTH: bottom = mono, middle = as it is, top = double width." },
        { "shpCruDepth", "CRUSH DEPTH: the most bit and sample-rate reduction at the top of the shape." },
        { "shpStuDepth", "STUTTER DEPTH: the repeats against the input." },
        { "shpTapDepth", "TAPE DEPTH: how far the speed falls at the bottom of the shape (100 % = stop)." },
        { "shpFltLow", "FILTER LOW: the cutoff at the bottom of the shape." },
        { "shpFltHigh", "FILTER HIGH: the cutoff at the top of the shape." },
        { "shpFltRes", "FILTER RESO: resonance." },
        { "shpCruDrive", "CRUSH DRIVE: soft saturation before the crush." },
        { "shpStuDecay", "STUTTER DECAY: each repeat quieter than the one before." },
        { "shpMix", "SHAPER MIX: the whole chain (HALF-TIME and modules) against its input." },
        { "shpOutput", "SHAPER OUTPUT: level after the chain (-12 .. +12 dB)." },
    };
    for (const auto& [k, text] : help)
        if (key == k)
            return text;
    return {};
}

void HamloRevolutionShaperPage::applyMaker(int maker)
{
    const int cells = grid > 0 ? grid : 8;
    auto shape = sh::make(maker, cells, static_cast<std::uint32_t>(juce::Time::getMillisecondCounter()), 0.5f);
    processor.setShape(module, shape);
    repaint();
}

void HamloRevolutionShaperPage::invertShape()
{
    processor.setShape(module, sh::inverted(processor.getShape(module)));
    repaint();
}

void HamloRevolutionShaperPage::drawAt(juce::Point<float> d, bool erase)
{
    const float fx = juce::jlimit(0.0f, 0.99999f, (d.x - kScreen.getX()) / kScreen.getWidth());
    const float fy = juce::jlimit(0.0f, 1.0f, (kScreen.getBottom() - 6.0f - d.y) / (kScreen.getHeight() - 12.0f));
    const float v = erase ? 0.0f : fy;
    auto shape = processor.getShape(module);
    if (grid > 0)
    {
        const int cell = static_cast<int>(fx * static_cast<float>(grid));
        const int per = sh::kPoints / grid;
        for (int i = cell * per; i < (cell + 1) * per && i < sh::kPoints; ++i)
            shape[static_cast<size_t>(i)] = v;
        lastPoint = -1;
    }
    else
    {
        const int point = static_cast<int>(fx * sh::kPoints);
        if (lastPoint >= 0 && lastPoint != point)
        {
            const int step = point > lastPoint ? 1 : -1;
            for (int i = lastPoint; i != point; i += step)
            {
                const float t = static_cast<float>(i - lastPoint) / static_cast<float>(point - lastPoint);
                shape[static_cast<size_t>(i)] = lastValue + (v - lastValue) * t;
            }
        }
        shape[static_cast<size_t>(point)] = v;
        lastPoint = point;
        lastValue = v;
    }
    processor.setShape(module, shape);
    repaint();
}

void HamloRevolutionShaperPage::mouseDown(const juce::MouseEvent& e)
{
    const auto d = toDesign(e.position);
    if (kSimpleButton.contains(d)) { if (onSimple) onSimple(); return; }
    if (kAdvancedButton.contains(d)) { if (onAdvanced) onAdvanced(); return; }
    if (kHalfOn.contains(d)) return setChoice("halfOn", value("halfOn") > 0.5 ? 0 : 1);
    for (int i = 0; i < sh::kSpeeds; ++i) if (speedRect(i).contains(d)) return setChoice("halfSpeed", i);
    for (int i = 0; i < sh::kLengths; ++i) if (lengthRect(i).contains(d)) return setChoice("halfLength", i);
    for (int i = 0; i < 2; ++i) if (modeRect(i).contains(d)) return setChoice("halfMode", i);
    for (int m = 0; m < sh::kModules; ++m) if (tabRect(m).contains(d)) return selectModule(m);
    if (kModuleOn.contains(d)) return setChoice(moduleId(module, "On"), value(moduleId(module, "On")) > 0.5 ? 0 : 1);
    for (int i = 0; i < sh::kRates; ++i) if (rateRect(i).contains(d)) return setChoice(moduleId(module, "Rate"), i);
    for (int i = 0; i < sh::kCurves; ++i) if (curveRect(i).contains(d)) return setChoice(moduleId(module, "Curve"), i);
    for (int i = 0; i < kMakerButtons; ++i)
        if (makerRect(i).contains(d))
        {
            if (i == kMakerButtons - 1) invertShape();
            else applyMaker(kMakerOrder[i]);
            return;
        }
    for (int i = 0; i < kGrids; ++i) if (gridRect(i).contains(d)) return setGrid(kGridCells[i]);
    if (module == sh::Filter)
        for (int i = 0; i < sh::kFilterTypes; ++i) if (optionRect(i).contains(d)) return setChoice("shpFltType", i);
    if (module == sh::Stutter)
        for (int i = 0; i < sh::kSlices; ++i) if (optionRect(i).contains(d)) return setChoice("shpStuSlice", i);
    if (kScreen.contains(d))
    {
        drawing = true;
        erasing = e.mods.isPopupMenu();
        lastPoint = -1;
        drawAt(d, erasing);
        return;
    }
    if (const int k = knobAt(d); k >= 0)
    {
        if (auto* prm = processor.parameter(knobId(k)))
        {
            dragKnob = k;
            dragStart = prm->getValue();
            dragStartY = e.position.y;
            prm->beginChangeGesture();
        }
    }
}

void HamloRevolutionShaperPage::mouseDrag(const juce::MouseEvent& e)
{
    if (drawing)
        return drawAt(toDesign(e.position), erasing);
    if (dragKnob < 0)
        return;
    if (auto* prm = processor.parameter(knobId(dragKnob)))
    {
        const float pixelsPerRange = (e.mods.isShiftDown() ? 900.0f : 220.0f) * scale;
        prm->setValueNotifyingHost(static_cast<float>(juce::jlimit(0.0, 1.0, dragStart + static_cast<double>((dragStartY - e.position.y) / pixelsPerRange))));
        repaint();
    }
}

void HamloRevolutionShaperPage::mouseUp(const juce::MouseEvent&)
{
    if (dragKnob >= 0)
        if (auto* prm = processor.parameter(knobId(dragKnob)))
            prm->endChangeGesture();
    dragKnob = -1;
    drawing = false;
    lastPoint = -1;
}

void HamloRevolutionShaperPage::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (const int k = knobAt(toDesign(e.position)); k >= 0)
        if (auto* prm = processor.parameter(knobId(k)))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost(prm->getDefaultValue());
            prm->endChangeGesture();
            repaint();
        }
}
} // namespace hpeq::ui
