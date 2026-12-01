#pragma once

#include <functional>

#include <juce_gui_basics/juce_gui_basics.h>

#include "DSP/RevolutionShaper.h"

namespace hpeq::standalone
{
class ModulePluginProcessor;
}

namespace hpeq::ui
{
// R19 (docs/SHAPER_HALFTIME.md): the SHAPER page of HamloRevolution, drawn in the same 1180 x 1080 frame as SIMPLE and
// ADVANCED (the preset screen keeps its place top left).
//   HALF-TIME: ON, SPEED 1/2 1/4 1/8 2X, LENGTH 1/4 1/2 1 BAR 2 BARS, TAPE / KEEP PITCH, SMOOTH, TAPE, MIX.
//   SHAPER: seven module tabs (VOLUME FILTER PAN WIDTH CRUSH STUTTER TAPE, a lamp on each that is on), the selected
//   module's ON, RATE and CURVE, a drawing screen (left button draws, right button erases, GRID snaps to cells, FREE
//   draws point by point), shape buttons, DEPTH and the module's own knobs, the chain's MIX and OUTPUT.
// It reads and writes the processor directly (parameters with host gestures, shapes as plug-in state).
class HamloRevolutionShaperPage final : public juce::Component, public juce::TooltipClient
{
public:
    explicit HamloRevolutionShaperPage(standalone::ModulePluginProcessor&);

    std::function<void()> onSimple, onAdvanced;

    int selectedModule() const noexcept { return module; }
    void selectModule(int);
    int gridCells() const noexcept { return grid; } // 0 = FREE
    void setGrid(int cells);
    // tests / the page's buttons
    void applyMaker(int maker);
    void invertShape();
    void drawAt(juce::Point<float> designPoint, bool erase); // one paint stroke point on the screen
    static juce::Rectangle<float> screenArea();

    juce::String helpKeyAt(juce::Point<float> local) const;
    juce::String getTooltip() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;

private:
    juce::Point<float> toDesign(juce::Point<float>) const;
    void drawStatic(juce::Graphics&) const;
    double value(const juce::String& id) const;
    void setChoice(const juce::String& id, int v);
    juce::String knobId(int knob) const; // the visible knobs: 0 DEPTH, 1..3 module's own, 4 MIX, 5 OUTPUT; HALF 6..8
    int knobAt(juce::Point<float> d) const;
    juce::Point<float> knobCentre(int knob) const;
    float knobScale(int knob) const;

    standalone::ModulePluginProcessor& processor;
    float scale = 1.0f;
    juce::Point<float> offset;
    juce::Image staticLayer;
    int module = 0, grid = 16;
    int dragKnob = -1;
    double dragStart = 0.0;
    float dragStartY = 0.0f;
    bool drawing = false, erasing = false;
    int lastPoint = -1;
    float lastValue = 0.0f;
};
} // namespace hpeq::ui
