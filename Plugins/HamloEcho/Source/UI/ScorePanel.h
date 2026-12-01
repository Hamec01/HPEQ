#pragma once
#include "Standalone/ModulePluginProcessor.h"
#include "UI/ModuleHelp.h"
#include "UI/BlackSteel.h"

namespace hpeq::ui
{
class ScorePanel final:public juce::Component,public HelpTarget,private juce::Timer
{
public:
    explicit ScorePanel(standalone::ModulePluginProcessor&);
    ~ScorePanel() override;
    void resized() override;
    juce::Rectangle<float> contentBounds() const override;
    juce::String helpKeyAt(juce::Point<float>) const override{return {};}
    // pages 0..4: ADVANCED's tabs (REFLECTIONS .. GLITCH / DETAILS); kSimple: the SIMPLE page (owner 2026-12-01)
    static constexpr int kSimple=5;
    void selectPage(int p);
    bool isSimple() const noexcept {return page==kSimple;}
    int stageHeight() const noexcept {return page==kSimple?760:980;}
    std::function<void(juce::String)> onCategory;
    std::function<void()> onLoadStart;
    std::function<void()> onStageChanged; // SIMPLE <-> ADVANCED: the stage height changed
private:
    class HardwareLook final:public juce::LookAndFeel_V4
    {
    public:
        HardwareLook();
        void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
        juce::Font getComboBoxFont(juce::ComboBox&) override;
        juce::Label* createSliderTextBox(juce::Slider&) override;
    };
    class Canvas final:public juce::Component
    {
    public:
        explicit Canvas(ScorePanel& p):owner(p){}
        void paint(juce::Graphics&) override;
        void mouseDown(const juce::MouseEvent&) override;
        ScorePanel& owner;juce::Image background;
    };
    struct Control
    {
        juce::String id;
        int page=0,tap=-1;
        juce::Rectangle<int> bounds;
        juce::Label caption;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderLink;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboLink;
    };
    void add(juce::String id,int page,juce::Rectangle<int>,juce::Slider::SliderStyle style=juce::Slider::RotaryHorizontalVerticalDrag,int tap=-1,juce::String caption={});
    juce::String simpleTimeText() const;
    juce::String simpleDescription() const;
    void showPage(int);
    void draw(juce::Graphics&);
    void drawKeyboard(juce::Graphics&);
    void keyboardClick(juce::Point<float>);
    juce::String help(const juce::String&) const;
    void timerCallback() override;
    standalone::ModulePluginProcessor& processor;
    HardwareLook look;
    Canvas canvas;
    std::vector<std::unique_ptr<Control>> controls;
    std::array<juce::TextButton,6> tabs;
    std::array<juce::TextButton,5> categories;
    std::array<juce::TextButton,8> quickMoves;
    juce::TextButton simpleBtn{"SIMPLE"},advancedBtn{"ADVANCED"},fasterBtn{"FASTER"},slowerBtn{"SLOWER"};
    int startedMove=-1,lastAdvancedPage=0,lastProgram=-1;
    std::array<juce::TextButton,8> tapSelectors;
    juce::TextButton loadStart{"LOAD START"},power{"ON"};
    juce::TextButton fillNotes{"FILL NOTES"};
    juce::ComboBox fillMode;
    juce::Slider fillStep;
    juce::ComboBox detailTap;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerLink;
    juce::TooltipWindow tooltip;
    int page=0,selectedTap=0;
    bool lastFl=true;
    juce::String category;
};
}
