#pragma once

#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>

class PulseAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit PulseAudioProcessorEditor(PulseAudioProcessor&);
    ~PulseAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void setupWebView();

#if BEATCONNECT_ACTIVATION_ENABLED
    void sendActivationState();
    void handleActivateLicense(const juce::var& data);
    void handleDeactivateLicense(const juce::var& data);
    void handleGetActivationStatus();
#endif

    PulseAudioProcessor& processorRef;

    // Relays
    std::unique_ptr<juce::WebSliderRelay> delayTimeRelay;
    std::unique_ptr<juce::WebSliderRelay> delaySyncRelay;
    std::unique_ptr<juce::WebSliderRelay> feedbackRelay;
    std::unique_ptr<juce::WebToggleButtonRelay> pingPongRelay;
    std::unique_ptr<juce::WebSliderRelay> modRateRelay;
    std::unique_ptr<juce::WebSliderRelay> modDepthRelay;
    std::unique_ptr<juce::WebSliderRelay> driftRelay;
    std::unique_ptr<juce::WebSliderRelay> lowCutRelay;
    std::unique_ptr<juce::WebSliderRelay> highCutRelay;
    std::unique_ptr<juce::WebSliderRelay> diffusionRelay;
    std::unique_ptr<juce::WebSliderRelay> saturationRelay;
    std::unique_ptr<juce::WebSliderRelay> modeRelay;
    std::unique_ptr<juce::WebSliderRelay> mixRelay;
    std::unique_ptr<juce::WebSliderRelay> widthRelay;
    std::unique_ptr<juce::WebSliderRelay> duckingRelay;
    std::unique_ptr<juce::WebToggleButtonRelay> bypassRelay;

    // Attachments
    std::unique_ptr<juce::WebSliderParameterAttachment> delayTimeAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> delaySyncAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> feedbackAttachment;
    std::unique_ptr<juce::WebToggleButtonParameterAttachment> pingPongAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> modRateAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> modDepthAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> driftAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> lowCutAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> highCutAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> diffusionAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> saturationAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> modeAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> mixAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> widthAttachment;
    std::unique_ptr<juce::WebSliderParameterAttachment> duckingAttachment;
    std::unique_ptr<juce::WebToggleButtonParameterAttachment> bypassAttachment;

    std::unique_ptr<juce::WebBrowserComponent> webView;

    class VisualizerTimer : public juce::Timer
    {
    public:
        VisualizerTimer(PulseAudioProcessorEditor& e) : editor(e) {}
        void timerCallback() override;
    private:
        PulseAudioProcessorEditor& editor;
    };
    VisualizerTimer visualizerTimer { *this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PulseAudioProcessorEditor)
};
