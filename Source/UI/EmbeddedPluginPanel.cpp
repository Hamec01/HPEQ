#include "UI/EmbeddedPluginPanel.h"
#include <cmath>

namespace hpeq::ui
{
EmbeddedPluginPanel::EmbeddedPluginPanel()
{
    addAndMakeVisible(viewport);viewport.setViewedComponent(&content,false);
    viewport.setScrollBarsShown(false,false);startTimerHz(10);
}
EmbeddedPluginPanel::~EmbeddedPluginPanel()
{
    stopTimer();cancelPendingUpdate();handleAsyncUpdate();detach();
}
void EmbeddedPluginPanel::detach()
{
    synchronizing=true;
    if(runtime)
    {
        if(onParameterGesture)for(int i=0;i<int(runtime->referenceProcessor().getParameters().size())&&i<native::kMaxParameters;++i)
            if(gestures[static_cast<size_t>(i)])if(auto* p=dynamic_cast<juce::RangedAudioParameter*>(runtime->referenceProcessor().getParameters()[i]))onParameterGesture(p->paramID,false);
        gestures.fill(false);
        if(runtime->kind()==FxType::Gain)native::installFaderActionBridge(runtime->referenceProcessor(),{});
        runtime->referenceProcessor().removeListener(this);
    }
    if(editor)
    {
        editor->removeComponentListener(this);
        // JUCE 8: the owner of an editor tells its processor before deleting it; ~AudioProcessorEditor does not.
        // Without this the processor kept a dangling active editor, so opening the same module again created
        // nothing ("Preparing the original plug-in editor..." until a preset replaced the processor).
        editor->getAudioProcessor()->editorBeingDeleted(editor.get());
    }
    editor.reset();runtime.reset();
    for(auto& flag:changed)flag.store(false);
    synchronizing=false;
}
void EmbeddedPluginPanel::refresh()
{
    const auto next=readRuntime?readRuntime():nullptr;
    // the same processor and its editor is up: nothing to do. The same processor without an editor (it could
    // not be created yet) is tried again on the next tick instead of waiting for a preset to swap the processor.
    if(next==runtime&&(editor!=nullptr||runtime==nullptr))return;
    detach();runtime=next;
    if(!runtime){repaint();return;}
    auto& processor=runtime->referenceProcessor();
    editor.reset(processor.createEditorIfNeeded());
    if(editor)
    {
        editor->setResizable(false,false);
        designWidth=editor->getWidth();designHeight=editor->getHeight();
        content.addAndMakeVisible(*editor);editor->addComponentListener(this);
    }
    structural=runtime->captureEditorState();
    if(runtime->kind()==FxType::Gain&&onFaderAction)
        native::installFaderActionBridge(processor,[this](int action){return onFaderAction(action);});
    processor.addListener(this);
    viewport.setViewPosition(0,0);resized();repaint();
}
void EmbeddedPluginPanel::resized()
{
    if(!editor||getWidth()<=0||getHeight()<=0)return;
    if(layingOut)return;const juce::ScopedValueSetter<bool> guard(layingOut,true);
    viewport.setBounds(getLocalBounds());
    // Owner 2026-12-01: the whole plug-in shows at once, whatever the rack window size; the user never has to
    // enlarge the rack or scroll to reach a control (before: below 65 % it scrolled at full width).
    const int width=getWidth();
    const float scale=std::min({static_cast<float>(width)/designWidth,static_cast<float>(getHeight())/designHeight,1.5f});
    content.setSize(width,getHeight());
    editor->setTransform(juce::AffineTransform::scale(scale).translated(
        .5f*(width-designWidth*scale),.5f*juce::jmax(0.f,getHeight()-designHeight*scale)));
}
void EmbeddedPluginPanel::componentMovedOrResized(juce::Component& child,bool,bool wasResized)
{
    if(wasResized && &child==editor.get()&&(child.getWidth()!=designWidth||child.getHeight()!=designHeight))
    {designWidth=child.getWidth();designHeight=child.getHeight();resized();}
}
void EmbeddedPluginPanel::paint(juce::Graphics& g)
{
    if(editor)return;
    g.setColour(juce::Colour(0xffd5bf7c));
    g.drawFittedText("Preparing the original plug-in editor...",getLocalBounds(),juce::Justification::centred,2);
}
void EmbeddedPluginPanel::audioProcessorParameterChanged(juce::AudioProcessor* processor,int index,float normalized)
{
    if(synchronizing||!runtime||runtime->isSynchronizingEditor()||index<0||index>=native::kMaxParameters)return;
    auto* parameter=dynamic_cast<juce::RangedAudioParameter*>(processor->getParameters()[index]);
    if(!parameter)return;
    const float physical=parameter->convertFrom0to1(normalized);
    pending[static_cast<size_t>(index)].store(physical,std::memory_order_relaxed);
    touchForwarded[static_cast<size_t>(index)].store(false,std::memory_order_relaxed);
    changed[static_cast<size_t>(index)].store(true,std::memory_order_release);
    runtime->requestEditorValue(index,physical);
    if(auto* manager=juce::MessageManager::getInstanceWithoutCreating();manager&&manager->isThisTheMessageThread()&&onParameterTouch&&(!readRuntime||readRuntime()==runtime)){
        onParameterTouch(parameter->paramID,normalized);touchForwarded[static_cast<size_t>(index)].store(true,std::memory_order_release);
    }
    triggerAsyncUpdate();
}
void EmbeddedPluginPanel::audioProcessorChanged(juce::AudioProcessor*,const ChangeDetails&)
{
    if(!synchronizing&&runtime&&!runtime->isSynchronizingEditor())triggerAsyncUpdate();
}
void EmbeddedPluginPanel::audioProcessorParameterChangeGestureBegin(juce::AudioProcessor* p,int index)
{
    if(index<0||index>=native::kMaxParameters)return;
    if(!runtime||(readRuntime&&readRuntime()!=runtime))return;
    if(onGesture&&!synchronizing)onGesture();
    if(onParameterGesture&&!synchronizing&&runtime&&!runtime->isSynchronizingEditor())
        if(auto* parameter=dynamic_cast<juce::RangedAudioParameter*>(p->getParameters()[index])){gestures[static_cast<size_t>(index)]=true;onParameterGesture(parameter->paramID,true);}
}
void EmbeddedPluginPanel::audioProcessorParameterChangeGestureEnd(juce::AudioProcessor* p,int index)
{
    if(index<0||index>=native::kMaxParameters||!gestures[static_cast<size_t>(index)])return;
    gestures[static_cast<size_t>(index)]=false;
    if(onParameterGesture&&!synchronizing&&runtime&&!runtime->isSynchronizingEditor())
        if(auto* parameter=dynamic_cast<juce::RangedAudioParameter*>(p->getParameters()[index]))onParameterGesture(parameter->paramID,false);
}
void EmbeddedPluginPanel::handleAsyncUpdate()
{
    if(flushing||!runtime||!readSlot||!onChange||(readRuntime&&readRuntime()!=runtime))return;
    const juce::ScopedValueSetter<bool> guard(flushing,true);
    auto slot=readSlot();if(slot.type!=runtime->kind()||slot.engineRevision!=native::kRevision)return;
    bool edited=false;
    const auto& parameters=runtime->referenceProcessor().getParameters();
    for(int index=0;index<parameters.size()&&index<native::kMaxParameters;++index)
        if(changed[static_cast<size_t>(index)].exchange(false,std::memory_order_acq_rel))
            if(auto* parameter=dynamic_cast<juce::RangedAudioParameter*>(parameters[index]))
            {
                slot.parameters.set(parameter->paramID,static_cast<double>(pending[static_cast<size_t>(index)].load(std::memory_order_relaxed)));
                if(!touchForwarded[static_cast<size_t>(index)].exchange(false,std::memory_order_acq_rel)&&onParameterTouch)
                    onParameterTouch(parameter->paramID,parameter->convertTo0to1(pending[static_cast<size_t>(index)].load(std::memory_order_relaxed)));
                edited=true;
            }
    if(slot.type==FxType::MonstaFx)
    {
        const auto bytes=runtime->captureEditorState();
        if(bytes!=structural){slot.nativeState=bytes;structural=bytes;edited=true;}
    }
    if(edited)onChange(slot);
}
void EmbeddedPluginPanel::timerCallback()
{
    if(!isShowing())return;
    refresh();
    // Scene and workbench buttons also edit native non-parameter state.
    if(runtime)runtime->synchronizeAutomatedEditor();
    if(runtime&&runtime->kind()==FxType::MonstaFx)handleAsyncUpdate();
}
}
