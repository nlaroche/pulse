#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ParameterIDs.h"

#if HAS_WEB_UI_DATA
#include "WebUIData.h"
#endif

PulseAudioProcessorEditor::PulseAudioProcessorEditor(PulseAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    setSize(850, 550);
    setResizable(false, false);

    // Create relays
    delayTimeRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::delayTime);
    delaySyncRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::delaySync);
    feedbackRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::feedback);
    pingPongRelay = std::make_unique<juce::WebToggleButtonRelay>(ParameterIDs::pingPong);
    modRateRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::modRate);
    modDepthRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::modDepth);
    driftRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::drift);
    lowCutRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::lowCut);
    highCutRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::highCut);
    diffusionRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::diffusion);
    saturationRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::saturation);
    modeRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::mode);
    mixRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::mix);
    widthRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::width);
    duckingRelay = std::make_unique<juce::WebSliderRelay>(ParameterIDs::ducking);
    bypassRelay = std::make_unique<juce::WebToggleButtonRelay>(ParameterIDs::bypass);

    setupWebView();

    // Create attachments
    auto& apvts = processorRef.getAPVTS();
    delayTimeAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::delayTime), *delayTimeRelay, nullptr);
    delaySyncAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::delaySync), *delaySyncRelay, nullptr);
    feedbackAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::feedback), *feedbackRelay, nullptr);
    pingPongAttachment = std::make_unique<juce::WebToggleButtonParameterAttachment>(*apvts.getParameter(ParameterIDs::pingPong), *pingPongRelay, nullptr);
    modRateAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::modRate), *modRateRelay, nullptr);
    modDepthAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::modDepth), *modDepthRelay, nullptr);
    driftAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::drift), *driftRelay, nullptr);
    lowCutAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::lowCut), *lowCutRelay, nullptr);
    highCutAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::highCut), *highCutRelay, nullptr);
    diffusionAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::diffusion), *diffusionRelay, nullptr);
    saturationAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::saturation), *saturationRelay, nullptr);
    modeAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::mode), *modeRelay, nullptr);
    mixAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::mix), *mixRelay, nullptr);
    widthAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::width), *widthRelay, nullptr);
    duckingAttachment = std::make_unique<juce::WebSliderParameterAttachment>(*apvts.getParameter(ParameterIDs::ducking), *duckingRelay, nullptr);
    bypassAttachment = std::make_unique<juce::WebToggleButtonParameterAttachment>(*apvts.getParameter(ParameterIDs::bypass), *bypassRelay, nullptr);

    visualizerTimer.startTimerHz(60);
}

PulseAudioProcessorEditor::~PulseAudioProcessorEditor()
{
    visualizerTimer.stopTimer();
}

void PulseAudioProcessorEditor::setupWebView()
{
    auto options = juce::WebBrowserComponent::Options{}
        .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
        .withWinWebView2Options(
            juce::WebBrowserComponent::Options::WinWebView2{}
                .withUserDataFolder(juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("Pulse"))
        )
        .withOptionsFrom(*delayTimeRelay)
        .withOptionsFrom(*delaySyncRelay)
        .withOptionsFrom(*feedbackRelay)
        .withOptionsFrom(*pingPongRelay)
        .withOptionsFrom(*modRateRelay)
        .withOptionsFrom(*modDepthRelay)
        .withOptionsFrom(*driftRelay)
        .withOptionsFrom(*lowCutRelay)
        .withOptionsFrom(*highCutRelay)
        .withOptionsFrom(*diffusionRelay)
        .withOptionsFrom(*saturationRelay)
        .withOptionsFrom(*modeRelay)
        .withOptionsFrom(*mixRelay)
        .withOptionsFrom(*widthRelay)
        .withOptionsFrom(*duckingRelay)
        .withOptionsFrom(*bypassRelay)
        .withNativeIntegrationEnabled()
#if BEATCONNECT_ACTIVATION_ENABLED
        .withEventListener("activateLicense", [this](const juce::var& data) { handleActivateLicense(data); })
        .withEventListener("deactivateLicense", [this](const juce::var& data) { handleDeactivateLicense(data); })
        .withEventListener("getActivationStatus", [this](const juce::var&) { handleGetActivationStatus(); })
#endif
        .withEventListener("getPluginInfo", [this](const juce::var&) {
            juce::DynamicObject::Ptr info = new juce::DynamicObject();
            info->setProperty("hasActivation", processorRef.hasActivationEnabled());
            info->setProperty("pluginId", processorRef.getPluginId());
            webView->emitEventIfBrowserIsVisible("pluginInfo", juce::var(info.get()));
        });

    webView = std::make_unique<juce::WebBrowserComponent>(options);
    addAndMakeVisible(*webView);

#if PULSE_DEV_MODE
    webView->goToURL("http://localhost:5173");
#elif HAS_WEB_UI_DATA
    webView->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());
#endif
}

void PulseAudioProcessorEditor::VisualizerTimer::timerCallback()
{
    if (editor.webView == nullptr) return;

    juce::DynamicObject::Ptr data = new juce::DynamicObject();
    data->setProperty("rms", editor.processorRef.getCurrentRMS());
    data->setProperty("peak", editor.processorRef.getCurrentPeak());
    data->setProperty("delayPhase", editor.processorRef.getDelayPhase());
    data->setProperty("feedbackLevel", editor.processorRef.getFeedbackLevel());
    data->setProperty("mode", editor.processorRef.getCurrentMode());
    data->setProperty("bypassed", editor.processorRef.isBypassed());

    editor.webView->emitEventIfBrowserIsVisible("visualizerData", juce::var(data.get()));
}

#if BEATCONNECT_ACTIVATION_ENABLED
void PulseAudioProcessorEditor::sendActivationState()
{
    auto* activation = processorRef.getActivation();
    if (activation == nullptr) return;

    juce::DynamicObject::Ptr data = new juce::DynamicObject();
    data->setProperty("isConfigured", activation->isConfigured());
    data->setProperty("isActivated", activation->isActivated());

    if (activation->isActivated())
    {
        auto info = activation->getActivationInfo();
        juce::DynamicObject::Ptr infoObj = new juce::DynamicObject();
        infoObj->setProperty("activationCode", juce::String(info.activationCode));
        infoObj->setProperty("machineId", juce::String(info.machineId));
        data->setProperty("info", juce::var(infoObj.get()));
    }

    webView->emitEventIfBrowserIsVisible("activationState", juce::var(data.get()));
}

void PulseAudioProcessorEditor::handleActivateLicense(const juce::var& data)
{
    auto* activation = processorRef.getActivation();
    if (activation == nullptr) return;

    auto code = data.getProperty("code", "").toString().toStdString();
    activation->activate(code,
        [this](beatconnect::ActivationStatus status, const beatconnect::ActivationInfo& info) {
            juce::MessageManager::callAsync([this, status, info]() {
                juce::DynamicObject::Ptr result = new juce::DynamicObject();
                result->setProperty("status", juce::String(beatconnect::statusToString(status)));
                if (status == beatconnect::ActivationStatus::Valid)
                {
                    juce::DynamicObject::Ptr infoObj = new juce::DynamicObject();
                    infoObj->setProperty("activationCode", juce::String(info.activationCode));
                    result->setProperty("info", juce::var(infoObj.get()));
                }
                webView->emitEventIfBrowserIsVisible("activationResult", juce::var(result.get()));
            });
        });
}

void PulseAudioProcessorEditor::handleDeactivateLicense(const juce::var&)
{
    auto* activation = processorRef.getActivation();
    if (activation == nullptr) return;

    activation->deactivate([this](beatconnect::ActivationStatus status) {
        juce::MessageManager::callAsync([this, status]() {
            juce::DynamicObject::Ptr result = new juce::DynamicObject();
            result->setProperty("status", juce::String(beatconnect::statusToString(status)));
            webView->emitEventIfBrowserIsVisible("deactivationResult", juce::var(result.get()));
        });
    });
}

void PulseAudioProcessorEditor::handleGetActivationStatus()
{
    sendActivationState();
}
#endif

void PulseAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0a0a0c));
}

void PulseAudioProcessorEditor::resized()
{
    if (webView)
        webView->setBounds(getLocalBounds());
}
