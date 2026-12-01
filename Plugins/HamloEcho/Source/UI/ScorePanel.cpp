#include "UI/ScorePanel.h"
#include "Standalone/QuickControls.h"
#include "Core/ModulePresets.h"
#include <algorithm>

namespace hpeq::ui
{
namespace
{
bool black(int n){const int k=n%12;return k==1||k==3||k==6||k==8||k==10;}
juce::Colour green(){return juce::Colour(0xff76f6a0);}
}
ScorePanel::HardwareLook::HardwareLook()
{
    setColour(juce::Slider::textBoxTextColourId,green());setColour(juce::Slider::textBoxBackgroundColourId,juce::Colour(0xff09130e));
    setColour(juce::Slider::textBoxOutlineColourId,steel::stencilDim);setColour(juce::Slider::thumbColourId,steel::stencil);
    setColour(juce::Slider::trackColourId,juce::Colour(0xff499567));setColour(juce::Slider::backgroundColourId,juce::Colour(0xff070b09));
    setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff101712));setColour(juce::ComboBox::textColourId,green());
    setColour(juce::ComboBox::outlineColourId,steel::stencilDim);setColour(juce::PopupMenu::backgroundColourId,juce::Colour(0xff111914));
    setColour(juce::PopupMenu::textColourId,steel::stencil);setColour(juce::TextButton::buttonColourId,juce::Colour(0xff26312b));
    setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff285d3c));setColour(juce::TextButton::textColourOffId,steel::stencil);
    setColour(juce::TextButton::textColourOnId,green());
}
juce::Font ScorePanel::HardwareLook::getComboBoxFont(juce::ComboBox&){return juce::Font(steel::monoFont(14));}
juce::Label* ScorePanel::HardwareLook::createSliderTextBox(juce::Slider& slider)
{auto* label=juce::LookAndFeel_V4::createSliderTextBox(slider);label->setFont(juce::Font(steel::monoFont(15)));return label;}
void ScorePanel::HardwareLook::drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float position,float start,float end,juce::Slider& slider)
{
    const juce::Point<float> centre{static_cast<float>(x)+w*.5f,static_cast<float>(y)+h*.48f};
    const float scale=juce::jmin(w,h)/118.f;
    steel::knobScale(g,centre,scale);steel::brassKnob(g,centre,start+(end-start)*position,scale,slider.isEnabled()?1.f:.4f);
}
ScorePanel::ScorePanel(standalone::ModulePluginProcessor& p):processor(p),canvas(*this),tooltip(this,600)
{
    setLookAndFeel(&look);addAndMakeVisible(canvas);canvas.setBounds(0,0,1180,980);
    const char* pages[]{"REFLECTIONS","LOOP / COLOR","FREQUENCY BANDS","SPACE","GLITCH / DETAILS","QUICK"};
    const char* groups[]{"VOCAL","DRUMS","SAMPLES","SYNTH","ATMOSPHERE"};
    for(int i=0;i<6;++i)
    {
        auto& button=tabs[static_cast<size_t>(i)];canvas.addAndMakeVisible(button);button.setButtonText(pages[i]);button.setBounds(32+223*juce::jmin(i,4),234,215,30);
        button.onClick=[this,i]{selectPage(i);};
    }
    for(int i=0;i<5;++i)
    {
        auto& group=categories[static_cast<size_t>(i)];canvas.addAndMakeVisible(group);group.setButtonText(groups[i]);group.setBounds(574+108*i,176,102,26);
        group.setTooltip("Filter the preset library without changing the sound. LOAD START loads the first matching recipe.");
        group.onClick=[this,i]{const juce::String names[]{"Vocal","Drums","Samples / Keys","Synth","Atmosphere / FX"};category=category==names[i]?juce::String{}:names[i];if(onCategory)onCategory(category);};
    }
    add("scoreSource",-1,{32,150,230,58},juce::Slider::IncDecButtons);
    add("scoreOctaves",-1,{300,150,230,58});
    canvas.addAndMakeVisible(fillMode);fillMode.addItem("Same note",1);fillMode.addItem("Step pattern",2);fillMode.setSelectedId(2);fillMode.setBounds(565,207,175,23);
    canvas.addAndMakeVisible(fillStep);fillStep.setRange(-12,12,1);fillStep.setValue(-12);fillStep.setSliderStyle(juce::Slider::IncDecButtons);
    fillStep.setTextBoxStyle(juce::Slider::TextBoxLeft,false,75,23);fillStep.setTextValueSuffix(" st");fillStep.setBounds(752,207,155,23);
    fillStep.setTooltip("Semitone interval between consecutive notes when Step pattern is selected.");
    canvas.addAndMakeVisible(fillNotes);fillNotes.setBounds(920,207,205,23);
    fillNotes.setTooltip("Fill all eight note cells starting from the selected reflection note. Enabled switches and rhythm stay as set. Notes beyond +/-24 st are visibly muted.");
    fillNotes.onClick=[this]{const int first=juce::roundToInt(processor.parameterValue("tap"+juce::String(selectedTap+1)+"Note"));
        const int step=fillMode.getSelectedId()==1?0:juce::roundToInt(fillStep.getValue());
        for(int t=0;t<8;++t){auto* p=processor.parameter("tap"+juce::String(t+1)+"Note");p->beginChangeGesture();processor.setParameterValue(p->paramID,juce::jlimit(0,127,first+t*step));p->endChangeGesture();}};
    add("scoreMix",-1,{45,805,150,130});add("scoreOutput",-1,{230,805,150,130});
    add("scoreWidth",-1,{415,805,150,130});add("scoreDuck",-1,{600,805,150,130});
    add("scoreFreeze",-1,{800,818,145,55});add("scoreRouting",-1,{800,880,145,55});add("scoreMixLock",-1,{975,818,150,55});add("scoreKeepDry",-1,{975,880,150,55});
    const char* fields[]{"On","Note","Time","Sync","Gain","Pan","Shape"};
    const int y[]{313,353,413,480,523,591,651},heights[]{50,55,61,50,61,55,50};
    for(int t=0;t<8;++t)
    {
        auto& select=tapSelectors[static_cast<size_t>(t)];canvas.addAndMakeVisible(select);select.setButtonText("ECHO "+juce::String(t+1));
        select.setBounds(38+139*t,281,127,27);select.onClick=[this,t]{selectedTap=t;detailTap.setSelectedId(t+1,juce::dontSendNotification);showPage(page);};
        for(int field=0;field<7;++field)
        {
            const auto style=field==1?juce::Slider::IncDecButtons:juce::Slider::LinearHorizontal;
            add("tap"+juce::String(t+1)+fields[field],0,{42+139*t,y[field],119,heights[field]},style,t);
        }
        const char* detailFields[]{"Fragment","Repeats","Low","High"};
        for(int d=0;d<4;++d)add("tap"+juce::String(t+1)+detailFields[d],4,{690+215*(d%2),350+180*(d/2),185,145},juce::Slider::RotaryHorizontalVerticalDrag,t);
        add("tap"+juce::String(t+1)+"SpaceSend",4,{690,700,400,65},juce::Slider::LinearHorizontal,t);
    }
    const char* loop[]{"scoreFeedback","scoreFeedbackMs","scoreFeedbackPitch","scoreDrive","scoreLowCut","scoreHighCut","scoreFeedbackSync","scoreColor"};
    for(int i=0;i<8;++i)add(loop[i],1,{75+270*(i%4),315+205*(i/4),215,150});
    add("scoreSwing",1,{420,680,340,55},juce::Slider::LinearHorizontal);
    add("scoreBands",2,{65,280,220,55});add("scoreSplitLow",2,{390,280,185,90});add("scoreSplitHigh",2,{650,280,185,90});
    const char* bandFields[]{"Time","Feedback","Gain","Pan"};
    for(int b=0;b<3;++b)for(int i=0;i<4;++i)add("band"+juce::String(b+1)+bandFields[i],2,{65+365*b+145*(i%2),435+160*(i/2),135,135});
    for(int b=0;b<3;++b)add("band"+juce::String(b+1)+"On",2,{215+365*b,371,135,50});
    const char* space[]{"scoreSpaceMix","scoreSpaceDecay","scoreSpaceSize","scoreSpaceDamping","scoreSpaceType","scoreSpaceRoute"};
    for(int i=0;i<6;++i)add(space[i],3,{110+335*(i%3),320+210*(i/3),245,160});
    add("scoreGlitch",4,{65,300,245,60});add("scoreGlitchTarget",4,{350,300,245,60});
    add("scoreGlitchMs",4,{65,415,230,170});add("scoreGlitchAmount",4,{350,415,230,170});
    canvas.addAndMakeVisible(detailTap);detailTap.setBounds(685,288,400,30);
    for(int t=0;t<8;++t)detailTap.addItem("Reflection "+juce::String(t+1)+" details",t+1);
    detailTap.setSelectedId(1);detailTap.onChange=[this]{selectedTap=detailTap.getSelectedId()-1;showPage(page);};
    canvas.addAndMakeVisible(loadStart);loadStart.setBounds(945,130,185,26);loadStart.onClick=[this]{if(onLoadStart)onLoadStart();};
    loadStart.setTooltip("Load the first preset matching the current genre and category. Filtering alone does not load a recipe.");
    canvas.addAndMakeVisible(power);power.setBounds(1040,94,90,28);power.setClickingTogglesState(true);power.setButtonText("BYPASS");
    powerLink=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.valueTreeState(),"bypass",power);
    for(int i=0;i<8;++i)
    {
        auto& b=quickMoves[static_cast<size_t>(i)];canvas.addAndMakeVisible(b);
        b.setButtonText(standalone::quickName(i));b.setBounds(45+137*i,182,130,34);
        b.setTooltip(juce::String(standalone::quickDescription(i))+" Starts a new echo: replaces the current one (MIX stays).");
        b.onClick=[this,i]{processor.startMove(i);startedMove=i;showPage(page);};
    }
    // SIMPLE (owner 2026-12-01): pick a preset or a move, then five knobs. They are the Note Score's own controls,
    // so ADVANCED shows the same sound in detail.
    const char* simpleKnobs[]{"scoreFeedback","scoreHighCut","scoreSpaceMix","scoreWidth","scoreMix"};
    const char* simpleNames[]{"REPEATS","TONE","SPACE","WIDTH","MIX"};
    for(int i=0;i<5;++i)add(simpleKnobs[i],kSimple,{45+183*(i+1),286,173,236},juce::Slider::RotaryHorizontalVerticalDrag,-1,simpleNames[i]);
    for(auto& c:controls)if(c->page==kSimple&&c->id=="scoreHighCut"&&c->slider)
    {
        c->slider->setTextValueSuffix({});
        c->slider->textFromValueFunction=[](double hz){return hz>=19999?juce::String("OPEN"):juce::String(hz/1000,1)+" kHz";};
        c->slider->valueFromTextFunction=[](const juce::String& t){const double v=t.getDoubleValue();return t.containsIgnoreCase("open")?20000.:v<100?v*1000:v;};
        c->slider->setTooltip("TONE: darker echoes to the left (high cut), OPEN = full brightness. The dry signal is not filtered.");
        c->slider->updateText();
    }
    add("scoreDuck",kSimple,{45,566,250,58},juce::Slider::LinearHorizontal,-1,"DUCK (QUIETER WHILE YOU PLAY)");
    add("scoreOutput",kSimple,{315,566,250,58},juce::Slider::LinearHorizontal,-1,"ECHO LEVEL");
    add("scoreFreeze",kSimple,{600,566,160,58},juce::Slider::RotaryHorizontalVerticalDrag,-1,"FREEZE");
    add("scoreKeepDry",kSimple,{785,566,160,58},juce::Slider::RotaryHorizontalVerticalDrag,-1,"KEEP DRY");
    add("scoreRouting",kSimple,{970,566,160,58},juce::Slider::RotaryHorizontalVerticalDrag,-1,"INSERT / SEND");
    for(auto* b:{&fasterBtn,&slowerBtn})canvas.addAndMakeVisible(*b);
    fasterBtn.setBounds(53,446,80,30);slowerBtn.setBounds(137,446,80,30);
    fasterBtn.setTooltip("Every echo and the repeat loop twice as fast (1/4 -> 1/8). Synced echoes stay in time.");
    slowerBtn.setTooltip("Every echo and the repeat loop twice as slow (1/8 -> 1/4). Synced echoes stay in time.");
    fasterBtn.onClick=[this]{processor.scaleTime(.5);};slowerBtn.onClick=[this]{processor.scaleTime(2);};
    for(auto* b:{&simpleBtn,&advancedBtn}){canvas.addAndMakeVisible(*b);b->setClickingTogglesState(false);}
    simpleBtn.setBounds(820,94,100,28);advancedBtn.setBounds(924,94,110,28);
    simpleBtn.setTooltip("Presets, moves and five knobs: the fast way to a good echo.");
    advancedBtn.setTooltip("Every echo of the same sound in detail: notes, timing, actions, bands, space and glitch.");
    simpleBtn.onClick=[this]{selectPage(kSimple);};advancedBtn.onClick=[this]{selectPage(lastAdvancedPage);};
    showPage(processor.editorPage()==0?kSimple:0);startTimerHz(10);
}
ScorePanel::~ScorePanel(){stopTimer();powerLink.reset();controls.clear();setLookAndFeel(nullptr);}
void ScorePanel::add(juce::String id,int targetPage,juce::Rectangle<int> bounds,juce::Slider::SliderStyle style,int tap,juce::String caption)
{
    const auto& specs=standalone::scoreParameterSpecs();const auto found=std::find_if(specs.begin(),specs.end(),[&](const auto& s){return s.id==id;});
    jassert(found!=specs.end());if(found==specs.end())return;
    auto c=std::make_unique<Control>();c->id=id;c->page=targetPage;c->tap=tap;c->bounds=bounds;
    juce::String title=found->name;if(title.startsWith("Score "))title=title.substring(6);
    if(tap>=0)title=title.fromFirstOccurrenceOf(" ",false,false).fromFirstOccurrenceOf(" ",false,false);
    if(caption.isNotEmpty())title=caption;
    c->caption.setText(title.toUpperCase(),juce::dontSendNotification);c->caption.setFont(juce::Font(steel::monoFont(12)));
    c->caption.setColour(juce::Label::textColourId,steel::stencil);c->caption.setJustificationType(juce::Justification::centred);
    const int labelHeight=tap>=0&&targetPage==0?14:20;
    c->caption.setBounds(bounds.withHeight(labelHeight));canvas.addAndMakeVisible(c->caption);
    if(found->choices.isEmpty())
    {
        c->slider=std::make_unique<juce::Slider>();auto& slider=*c->slider;
        slider.setSliderStyle(style);slider.setTextBoxStyle(style==juce::Slider::IncDecButtons?juce::Slider::TextBoxLeft:juce::Slider::TextBoxBelow,false,style==juce::Slider::IncDecButtons?bounds.getWidth()-38:bounds.getWidth()-4,24);
        slider.setComponentID(id);slider.setBounds(bounds.withTrimmedTop(labelHeight+1));slider.setRange(found->minimum,found->maximum,found->interval);
        slider.setDoubleClickReturnValue(true,found->defaultValue);slider.setTooltip(help(id));
        if(id=="scoreSource"||id.endsWith("Note"))
        {
            slider.textFromValueFunction=[this](double value){return standalone::noteName(juce::roundToInt(value),processor.parameterValue("scoreOctaves")<.5);};
            slider.valueFromTextFunction=[this,id](const juce::String& text){const int note=standalone::parseNote(text,processor.parameterValue("scoreOctaves")<.5);return note<0?processor.parameterValue(id):static_cast<double>(note);};
        }
        else {slider.setNumDecimalPlacesToDisplay(found->interval>=1?0:found->unit=="ms"||found->unit=="Hz"?1:2);slider.setTextValueSuffix(found->unit.isEmpty()?juce::String{}:" "+found->unit);}
        if(tap>=0)slider.onDragStart=[this,tap]{selectedTap=tap;showPage(page);};
        canvas.addAndMakeVisible(slider);c->sliderLink=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.valueTreeState(),id,slider);
        // JUCE's attachment installs its own text callbacks. Apply note/precision
        // formatting afterwards so typed notes do not revert to numeric MIDI text.
        if(id=="scoreSource"||id.endsWith("Note"))
        {
            slider.setTextValueSuffix({});
            slider.textFromValueFunction=[this](double value){return standalone::noteName(juce::roundToInt(value),processor.parameterValue("scoreOctaves")<.5);};
            slider.valueFromTextFunction=[this,id](const juce::String& text){const int note=standalone::parseNote(text,processor.parameterValue("scoreOctaves")<.5);return note<0?processor.parameterValue(id):static_cast<double>(note);};
        }
        else
        {
            const bool percent=id=="quickMotion"||id=="quickSpace"||id=="scoreMix"||id=="scoreWidth"||id=="scoreDuck"||id=="scoreFeedback"||id=="scoreSpaceMix"||id=="scoreGlitchAmount"||id=="scoreSwing"||id.endsWith("SpaceSend")||(id.startsWith("band")&&id.endsWith("Feedback"));
            if(percent)
            {
                slider.setTextValueSuffix({});slider.textFromValueFunction=[](double value){return juce::String(value*100,0)+" %";};
                slider.valueFromTextFunction=[](const juce::String& text){const double value=text.getDoubleValue();return text.containsChar('%')||std::abs(value)>1?value/100:value;};
            }
            else
            {
                const int decimals=found->interval>=1?0:found->unit=="ms"||found->unit=="Hz"?1:found->unit=="dB"?1:2;
                slider.textFromValueFunction=[decimals](double value){return juce::String(value,decimals);};
            }
        }
        if(id=="quickTime")
        {
            slider.textFromValueFunction=[this](double value){const int division=standalone::quickDivision(static_cast<float>(value));return processor.parameterValue("quickSync")>.5?standalone::scoreParameterSpecs()[standalone::scoreparam::FeedbackSync].choices[division]:juce::String(standalone::quickMilliseconds(static_cast<float>(value)),1)+" ms";};
            slider.valueFromTextFunction=[this](const juce::String& text)->double{if(processor.parameterValue("quickSync")>.5){const auto& labels=standalone::scoreParameterSpecs()[standalone::scoreparam::FeedbackSync].choices;const int d=labels.indexOf(text.trim());return d>=1?standalone::quickTimeForDivision(d):processor.parameterValue("quickTime");}return juce::jlimit(0.,1.,std::log(juce::jlimit(1.,2000.,text.getDoubleValue()))/std::log(2000.));};
        }
        slider.updateText();
    }
    else
    {
        c->combo=std::make_unique<juce::ComboBox>();c->combo->setComponentID(id);c->combo->addItemList(found->choices,1);c->combo->setBounds(bounds.withTrimmedTop(labelHeight+2).withHeight(tap>=0&&targetPage==0?24:27));c->combo->setTooltip(help(id));
        canvas.addAndMakeVisible(*c->combo);c->comboLink=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.valueTreeState(),id,*c->combo);
    }
    controls.push_back(std::move(c));
}
juce::String ScorePanel::help(const juce::String& id) const
{
    if(id=="quickTime")return "Set the primary delay. Host Sync follows tempo; Milliseconds covers 1-2000 ms. Pitched echoes need at least 80 ms; captured actions add their fragment window.";
    if(id=="quickMotion")return "Add reflections, loop feedback and movement for the selected move. Note Fall/Rise add source-relative intervals and an accumulating pitch step. No automatic note detection.";
    if(id=="quickSpace")return "Blend in the existing Note Score spatial field and lengthen its decay. Zero adds no spatial effect.";
    if(id=="quickSync")return "Choose host-tempo divisions or free milliseconds for TIME. MIX is independent; zero Mix is dry in Insert.";
    if(id=="scoreSource")return "Declare the incoming source note. Echo transposes the complete audio relative to this reference; it does not identify notes or separate chords.";
    if(id=="scoreOctaves")return "Labels only: FL Studio C5 = MIDI 60; Standard C4 = MIDI 60. Stored MIDI notes and audio do not change.";
    if(id.endsWith("Note"))return "Type a note such as C5, F#4, Db4 or a MIDI number. Supported interval is +/-24 semitones from SOURCE. Out-of-range reflections are muted and marked red.";
    if(id=="scoreMix")return "Ordinary Insert dry/wet balance. Send is wet-only and retains this Insert value for your return to Insert.";
    if(id=="scoreKeepDry")return "Insert: keep the original at full level and add MIX times the echoes. Off: MIX crossfades from dry to echoes.";
    if(id=="scoreMixLock")return "Keep the current Mix when loading factory presets. Loading a project restores its complete saved state.";
    if(id=="scoreFeedbackPitch")return "One pitch step per feedback round. A -12 step descends one octave each time; 0 repeats at the same pitch. Independent of the initial reflection notes.";
    if(id=="scoreSwing")return "Delay synced reflections 2, 4, 6 and 8 by this fraction of a sixteenth note. Free-time reflections are unchanged.";
    if(id.endsWith("SpaceSend"))return "Send this reflection into the spatial field in After Echo or In Feedback routing. Before Echo applies space before all reflections and uses its global Amount.";
    if(id=="scoreFreeze")return "Close the input and hold the rendered loop texture. Output filtering, Width, Mix and Wet Output remain available.";
    if(id.contains("SpaceRoute"))return "Place the spatial field after the echoes, in their feedback loop, or before the note/reflection engine.";
    if(id.startsWith("band"))return "Independent timing, feedback, level and placement. Neutral bands recombine exactly. A shared feedback safety trim bounds the combined band returns when their total feedback is high.";
    if(id.endsWith("Shape")||id.contains("Glitch"))return "Transform captured audio: backwards playback, repeated fragments, slowing tape or omissions. Tail targeting can transform only the spatial field.";
    if(id.endsWith("Time")||id.endsWith("Sync"))return "Requested delay or host-tempo division. Forward pitched repeats have an 80 ms minimum capture delay. Reverse and fragment actions need an additional captured window.";
    if(id.endsWith("Fragment"))return "Captured fragment duration, 50-2000 ms. Reverse preserves fragment playback duration even when its already-transposed source is pitched.";
    if(id.endsWith("Low")||id.endsWith("High")||id.contains("Cut"))return "Thin or darken this wet signal. Minimum Low Cut and maximum High Cut bypass their filters.";
    return "Shape the wet repeats and their spatial field. Double-click a slider to restore its default; hover timing, note and routing controls for capture details.";
}
void ScorePanel::showPage(int next)
{
    page=next;const bool simple=page==kSimple;
    if(!simple)lastAdvancedPage=page;
    canvas.setBounds(0,0,1180,stageHeight());resized();
    for(auto& c:controls)
    {
        // page -1: ADVANCED's shared strip (all five tabs); SOURCE / NOTE LABELS only on REFLECTIONS, where notes are
        const bool noteRow=c->id=="scoreSource"||c->id=="scoreOctaves";
        const bool common=c->page<0&&!simple&&(!noteRow||page==0);
        const bool visible=common||(c->page==page&&(page!=4||c->tap<0||c->tap==selectedTap));
        c->caption.setVisible(visible);if(c->slider)c->slider->setVisible(visible);if(c->combo)c->combo->setVisible(visible);
    }
    for(int i=0;i<6;++i){auto& t=tabs[static_cast<size_t>(i)];t.setVisible(!simple&&i!=kSimple);t.setToggleState(i==page,juce::dontSendNotification);}
    for(int i=0;i<8;++i){auto& b=quickMoves[static_cast<size_t>(i)];b.setVisible(simple);b.setToggleState(i==startedMove,juce::dontSendNotification);}
    for(auto* b:{&fasterBtn,&slowerBtn})b->setVisible(simple);
    simpleBtn.setToggleState(simple,juce::dontSendNotification);advancedBtn.setToggleState(!simple,juce::dontSendNotification);
    for(auto& b:categories)b.setVisible(!simple);
    loadStart.setVisible(!simple);
    fillMode.setVisible(page==0);fillStep.setVisible(page==0);fillNotes.setVisible(page==0);
    for(int t=0;t<8;++t){tapSelectors[static_cast<size_t>(t)].setVisible(page==0);tapSelectors[static_cast<size_t>(t)].setToggleState(t==selectedTap,juce::dontSendNotification);}
    detailTap.setVisible(page==4);canvas.repaint();
    if(onStageChanged)onStageChanged();
}
void ScorePanel::selectPage(int p)
{
    const int next=juce::jlimit(0,kSimple,p);
    processor.retireQuick(); // a 0.2.2 QUICK project: its score, same sound
    processor.setEditorPage(next==kSimple?0:1);showPage(next);
}
juce::Rectangle<float> ScorePanel::contentBounds() const
{
    return juce::Rectangle<float>(0,0,1180,static_cast<float>(stageHeight())).transformedBy(canvas.getTransform());
}
void ScorePanel::resized()
{
    const float h=static_cast<float>(stageHeight());
    const float scale=juce::jmin(getWidth()/1180.f,getHeight()/h);
    canvas.setTransform(juce::AffineTransform::scale(scale).translated((getWidth()-1180*scale)*.5f,(getHeight()-h*scale)*.5f));
}
juce::String ScorePanel::simpleTimeText() const
{
    const auto& labels=standalone::scoreParameterSpecs()[standalone::scoreparam::FeedbackSync].choices;
    const auto timeOf=[&](const juce::String& sync,const juce::String& ms)
    {const int d=juce::roundToInt(processor.parameterValue(sync));return d>0?labels[d]:juce::String(processor.parameterValue(ms),0)+" ms";};
    for(int t=1;t<=8;++t)if(processor.parameterValue("tap"+juce::String(t)+"On")>.5)
        return timeOf("tap"+juce::String(t)+"Sync","tap"+juce::String(t)+"Time");
    return timeOf("scoreFeedbackSync","scoreFeedbackMs");
}
juce::String ScorePanel::simpleDescription() const
{
    if(startedMove>=0)return juce::String(standalone::quickName(startedMove))+": "+standalone::quickDescription(startedMove);
    const int program=processor.getCurrentProgram();
    const auto& bank=hpeq::presets::factoryModulePresets(processor.getSpec().type);
    if(program<=0||program>static_cast<int>(bank.size()))return "Clean start: pick a preset (screen, top left) or a move, then raise MIX.";
    const auto& preset=bank[static_cast<size_t>(program-1)];
    const juce::String name(preset.name),note(preset.note);
    return note.isNotEmpty()?note:name; // the notes start with the preset's own name
}

void ScorePanel::Canvas::paint(juce::Graphics& g)
{
    if(background.isNull()||background.getHeight()!=getHeight())
    {background=juce::Image(juce::Image::RGB,1180,getHeight(),true);juce::Graphics bg(background);steel::panel(bg,1180,static_cast<float>(getHeight()),4321);steel::nameplate(bg,{410,42,350,94},"HamloEcho","SCORE / STEREO","0421");}
    g.drawImageAt(background,0,0);owner.draw(g);
}
void ScorePanel::Canvas::mouseDown(const juce::MouseEvent& e){owner.keyboardClick(e.position);}
void ScorePanel::draw(juce::Graphics& g)
{
    const int source=juce::roundToInt(processor.parameterValue("scoreSource"));
    steel::lcdWindow(g,{820,43,310,38});steel::lcdText(g,{829,45,292,34},"WET "+juce::String(processor.scoreOutputDb(),1)+" dB",16);
    g.setColour(green());g.setFont(juce::Font(steel::monoFont(13)));
    if(page==0)g.drawText("MIDI "+juce::String(source)+" / "+juce::String(440*std::pow(2.,(source-69)/12.),2)+" Hz",32,209,240,20,juce::Justification::centred);
    if(page==kSimple)
    {
        g.setColour(steel::stencilDim);g.setFont(juce::Font(steel::monoFont(13)));
        g.drawText("1   PICK A PRESET (SCREEN, TOP LEFT)  OR  START FROM A MOVE",45,154,1090,22,juce::Justification::centredLeft);
        g.setColour(green());g.setFont(juce::Font(steel::monoFont(14)));
        g.drawFittedText(simpleDescription(),45,222,1090,34,juce::Justification::centred,2);
        g.setColour(steel::stencilDim);g.setFont(juce::Font(steel::monoFont(13)));
        g.drawText("2   SHAPE IT",45,262,1090,20,juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff101813).withAlpha(.65f));g.fillRoundedRectangle({32,282,1115,250},8);
        // TIME: what the first echo plays on, and x2 / x0.5 for the whole echo
        g.setColour(steel::stencil);g.setFont(juce::Font(steel::monoFont(12)));g.drawText("TIME",45,286,183,20,juce::Justification::centred);
        steel::lcdWindow(g,{58,340,154,60});steel::lcdText(g,{62,342,146,56},simpleTimeText(),22);
        g.setColour(steel::stencilDim);g.setFont(juce::Font(steel::monoFont(11)));g.drawText("FIRST ECHO",45,404,183,18,juce::Justification::centred);
        g.drawHorizontalLine(548,32,1147);
        g.setFont(juce::Font(steel::monoFont(12)));
        g.drawText("ADVANCED shows this same sound in detail: every echo's note, time, level, pan and action, bands, space, glitch.",45,650,1090,20,juce::Justification::centred);
        g.setColour(steel::stencilDim);g.drawHorizontalLine(718,32,1147);
        g.setFont(juce::Font(steel::monoFont(13)));g.setColour(green());
        g.drawText("HOST "+juce::String(processor.getHostBpm(),1)+" BPM",38,726,1100,23,juce::Justification::centred);
        return;
    }
    if(page==0)
    {
        for(int t=0;t<8;++t)
        {
            const auto id="tap"+juce::String(t+1);const bool unsupported=processor.parameterValue(id+"On")>.5&&std::abs(processor.parameterValue(id+"Note")-source)>24;
            g.setColour(juce::Colour(0xff0d1510).withAlpha(.85f));g.fillRoundedRectangle({32.f+139*t,275,139-8.f,436},5);
            g.setColour(unsupported?juce::Colour(0xffef776b):t==selectedTap?green():steel::stencilDim);g.drawRoundedRectangle({32.f+139*t,275,131,436},5,1);
            if(unsupported)g.drawText("RANGE +/-24",37+139*t,705,122,20,juce::Justification::centred);
            else if(processor.parameterValue(id+"On")>.5&&processor.parameterValue(id+"Shape")>0&&processor.parameterValue(id+"Shape")<4)
                g.drawText("CAP +"+juce::String(processor.parameterValue(id+"Fragment"),0)+"ms",37+139*t,693,122,18,juce::Justification::centred);
        }
        drawKeyboard(g);
    }
    else
    {
        g.setColour(juce::Colour(0xff101813).withAlpha(.65f));g.fillRoundedRectangle({32,275,1115,510},8);
        g.setColour(steel::stencil);g.setFont(juce::Font(steel::monoFont(15)));
        if(page==1)g.drawText("SOURCE -> NOTE REFLECTIONS -> LOOP CHARACTER -> PITCH STEP -> REPEAT",55,750,1070,30,juce::Justification::centred);
        if(page==2){const char* titles[]{"LOW","MID","HIGH"};for(int b=0;b<3;++b)g.drawText(titles[b],65+365*b,401,135,28,juce::Justification::centred);}
        if(page==3)g.drawText("ROOM: discrete space   /   PLATE: dense short loops   /   CLOUD: expanded field",55,735,1070,30,juce::Justification::centred);
        if(page==4)g.drawFittedText("TEXTURE CAPTURE: "+juce::String(processor.parameterValue("scoreGlitchMs"),0)+" ms\nREPEAT: paired fragments  /  STUTTER: x4",65,655,530,105,juce::Justification::centred,3);
    }
    g.setColour(steel::stencilDim);g.drawHorizontalLine(797,32,1147);
    g.setFont(juce::Font(steel::monoFont(13)));g.setColour(green());
    const char* hints[]{"REFLECTIONS: up to 8 echoes. Click a key to set the selected echo's note (pitch).",
                        "LOOP / COLOR: how the echoes repeat - feedback, loop time, pitch step and tape colour.",
                        "FREQUENCY BANDS: low / mid / high echo at their own time, level and pan.",
                        "SPACE: a room, plate or cloud after, inside or before the echoes.",
                        "GLITCH / DETAILS: repeat, reverse, stutter and tape stop; one echo's fragment and filters."};
    g.drawText("HOST "+juce::String(processor.getHostBpm(),1)+" BPM   |   "+juce::String(hints[juce::jlimit(0,4,page)]),38,948,1100,23,juce::Justification::centred);
}
void ScorePanel::drawKeyboard(juce::Graphics& g)
{
    const int root=juce::roundToInt(processor.parameterValue("scoreSource")),first=juce::jmax(0,root-24),last=juce::jmin(127,root+24);
    const int chosen=juce::roundToInt(processor.parameterValue("tap"+juce::String(selectedTap+1)+"Note"));
    int whites=0;for(int n=first;n<=last;++n)if(!black(n))++whites;
    const float width=1110.f/juce::jmax(1,whites);float x=35;
    for(int n=first;n<=last;++n)
        if(!black(n))
        {g.setColour(n==chosen?green():juce::Colour(0xffc9c7b6));g.fillRect(x,727.f,width-1,61.f);g.setColour(juce::Colours::black);
            if(n%12==0)g.drawText(standalone::noteName(n,processor.parameterValue("scoreOctaves")<.5),static_cast<int>(x),762,static_cast<int>(width),22,juce::Justification::centred);x+=width;}
    x=35;
    for(int n=first;n<=last;++n)
        if(!black(n))x+=width;else{g.setColour(n==chosen?green():juce::Colour(0xff151b17));g.fillRect(x-width*.31f,727.f,width*.62f,37.f);}
}
void ScorePanel::keyboardClick(juce::Point<float> p)
{
    if(page!=0||p.y<727||p.y>788||p.x<35||p.x>1145)return;
    const int root=juce::roundToInt(processor.parameterValue("scoreSource")),first=juce::jmax(0,root-24),last=juce::jmin(127,root+24);
    int whites=0;for(int n=first;n<=last;++n)if(!black(n))++whites;const float width=1110.f/juce::jmax(1,whites);
    int chosen=-1;float x=35;
    for(int n=first;n<=last;++n)if(!black(n)){if(p.x>=x&&p.x<x+width)chosen=n;x+=width;}
    if(p.y<764){x=35;for(int n=first;n<=last;++n)if(!black(n))x+=width;else if(p.x>=x-width*.31f&&p.x<x+width*.31f)chosen=n;}
    if(chosen>=0){const auto id="tap"+juce::String(selectedTap+1)+"Note";auto* parameter=processor.parameter(id);parameter->beginChangeGesture();processor.setParameterValue(id,chosen);parameter->endChangeGesture();}
}
void ScorePanel::timerCallback()
{
    // a preset loaded (here or from the host) ends "started from a move"
    const int program=processor.getCurrentProgram();
    if(startedMove>=0&&(program!=lastProgram||!processor.presetModified())){startedMove=-1;showPage(page);}
    lastProgram=program;
    if(page==kSimple){fasterBtn.setEnabled(processor.canScaleTime(.5));slowerBtn.setEnabled(processor.canScaleTime(2));}
    const bool fl=processor.parameterValue("scoreOctaves")<.5;
    if(fl!=lastFl){lastFl=fl;for(auto& c:controls)if(c->slider&&(c->id=="scoreSource"||c->id.endsWith("Note")))c->slider->updateText();}
    for(int i=0;i<5;++i){const juce::String names[]{"Vocal","Drums","Samples / Keys","Synth","Atmosphere / FX"};categories[static_cast<size_t>(i)].setToggleState(category==names[i],juce::dontSendNotification);}
    canvas.repaint();
}
}
