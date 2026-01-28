/*
  ==============================================================================
    PULSE - Creative Delay and Echo Processor
    Multi-character delay with modulation, diffusion, and ducking
  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ParameterIDs.h"

PulseAudioProcessor::PulseAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout()),
      rng(std::random_device{}())
{
    loadProjectData();
}

PulseAudioProcessor::~PulseAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout PulseAudioProcessor::createParameterLayout()
{
    using namespace ParameterIDs;
    using namespace ParameterIDs::Ranges;

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Delay section
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { delayTime, 1 }, "Delay Time",
        juce::NormalisableRange<float>(delayTimeMin, delayTimeMax, 1.0f, 0.4f),
        delayTimeDefault, juce::AudioParameterFloatAttributes().withLabel("ms")
    ));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { delaySync, 1 }, "Sync",
        juce::StringArray { "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2T",
                            "1/2", "1/1T", "1/1", "1/32D", "1/16D", "1/8D", "1/4D", "1/2D" },
        delaySyncDefault
    ));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { feedback, 1 }, "Feedback",
        juce::NormalisableRange<float>(feedbackMin, feedbackMax, 0.1f),
        feedbackDefault, juce::AudioParameterFloatAttributes().withLabel("%")
    ));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { pingPong, 1 }, "Ping Pong", false
    ));

    // Modulation section
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { modRate, 1 }, "Mod Rate",
        juce::NormalisableRange<float>(modRateMin, modRateMax, 0.1f),
        modRateDefault, juce::AudioParameterFloatAttributes().withLabel("%")
    ));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { modDepth, 1 }, "Mod Depth",
        juce::NormalisableRange<float>(modDepthMin, modDepthMax, 0.1f),
        modDepthDefault, juce::AudioParameterFloatAttributes().withLabel("%")
    ));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { drift, 1 }, "Drift",
        juce::NormalisableRange<float>(driftMin, driftMax, 0.1f),
        driftDefault, juce::AudioParameterFloatAttributes().withLabel("%")
    ));

    // Tone section
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { lowCut, 1 }, "Low Cut",
        juce::NormalisableRange<float>(lowCutMin, lowCutMax, 0.1f),
        lowCutDefault, juce::AudioParameterFloatAttributes().withLabel("%")
    ));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { highCut, 1 }, "High Cut",
        juce::NormalisableRange<float>(highCutMin, highCutMax, 0.1f),
        highCutDefault, juce::AudioParameterFloatAttributes().withLabel("%")
    ));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { diffusion, 1 }, "Diffusion",
        juce::NormalisableRange<float>(diffusionMin, diffusionMax, 0.1f),
        diffusionDefault, juce::AudioParameterFloatAttributes().withLabel("%")
    ));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { saturation, 1 }, "Saturation",
        juce::NormalisableRange<float>(saturationMin, saturationMax, 0.1f),
        saturationDefault, juce::AudioParameterFloatAttributes().withLabel("%")
    ));

    // Character mode
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { mode, 1 }, "Mode",
        juce::StringArray { "Digital", "Tape", "Analog", "Glitch" },
        modeDefault
    ));

    // Output section
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { mix, 1 }, "Mix",
        juce::NormalisableRange<float>(mixMin, mixMax, 0.1f),
        mixDefault, juce::AudioParameterFloatAttributes().withLabel("%")
    ));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { width, 1 }, "Width",
        juce::NormalisableRange<float>(widthMin, widthMax, 1.0f),
        widthDefault, juce::AudioParameterFloatAttributes().withLabel("%")
    ));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { ducking, 1 }, "Ducking",
        juce::NormalisableRange<float>(duckingMin, duckingMax, 0.1f),
        duckingDefault, juce::AudioParameterFloatAttributes().withLabel("%")
    ));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { bypass, 1 }, "Bypass", false
    ));

    return { params.begin(), params.end() };
}

void PulseAudioProcessor::loadProjectData()
{
#if HAS_PROJECT_DATA
    int dataSize = 0;
    const char* data = ProjectData::getNamedResource("project_data_json", dataSize);

    if (data == nullptr || dataSize == 0) return;

    auto parsed = juce::JSON::parse(juce::String::fromUTF8(data, dataSize));
    if (parsed.isVoid()) return;

    pluginId = parsed.getProperty("pluginId", "").toString();
    apiBaseUrl = parsed.getProperty("apiBaseUrl", "").toString();
    supabaseKey = parsed.getProperty("supabasePublishableKey", "").toString();
    buildFlags = parsed.getProperty("flags", juce::var());

#if BEATCONNECT_ACTIVATION_ENABLED
    bool enableActivation = static_cast<bool>(buildFlags.getProperty("enableActivationKeys", false));
    if (enableActivation && pluginId.isNotEmpty())
    {
        beatconnect::ActivationConfig config;
        config.apiBaseUrl = apiBaseUrl.toStdString();
        config.pluginId = pluginId.toStdString();
        config.supabaseKey = supabaseKey.toStdString();
        activation = beatconnect::Activation::create(config);
    }
#endif
#endif
}

bool PulseAudioProcessor::hasActivationEnabled() const
{
#if HAS_PROJECT_DATA && BEATCONNECT_ACTIVATION_ENABLED
    return static_cast<bool>(buildFlags.getProperty("enableActivationKeys", false));
#else
    return false;
#endif
}

void PulseAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock * 2);
    spec.numChannels = 2;

    lowCutFilter.prepare(spec);
    lowCutFilter.setType(juce::dsp::StateVariableTPTFilterType::highpass);

    highCutFilter.prepare(spec);
    highCutFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);

    // Clear delay lines
    delayLineL.fill(0.0f);
    delayLineR.fill(0.0f);
    writePos = 0;

    // Reset diffusers with prime-number delays
    const int diffDelays[4] = { 113, 337, 563, 787 };
    for (int ch = 0; ch < 2; ++ch) {
        for (int i = 0; i < 4; ++i) {
            std::memset(diffuser[ch][i].buffer, 0, sizeof(diffuser[ch][i].buffer));
            diffuser[ch][i].writePos = 0;
            diffuser[ch][i].delayLength = diffDelays[i];
            diffuser[ch][i].feedback = 0.5f;
        }
    }

    // Smoothing
    delayTimeSmoothed.reset(sampleRate, 0.05);
    feedbackSmoothed.reset(sampleRate, 0.02);
    mixSmoothed.reset(sampleRate, 0.02);
    widthSmoothed.reset(sampleRate, 0.02);

    delayTimeSmoothed.setCurrentAndTargetValue(apvts.getRawParameterValue(ParameterIDs::delayTime)->load());
    feedbackSmoothed.setCurrentAndTargetValue(apvts.getRawParameterValue(ParameterIDs::feedback)->load() / 100.0f);
    mixSmoothed.setCurrentAndTargetValue(apvts.getRawParameterValue(ParameterIDs::mix)->load() / 100.0f);
    widthSmoothed.setCurrentAndTargetValue(apvts.getRawParameterValue(ParameterIDs::width)->load() / 100.0f);

    duckEnvelope = 0.0f;
    modPhase = 0.0f;
    driftPhase = 0.0f;
    driftValue = 0.0f;
    driftTarget = 0.0f;
    feedbackState[0] = feedbackState[1] = 0.0f;
    glitchCounter = 0;
    glitchActive = false;
}

void PulseAudioProcessor::releaseResources()
{
    lowCutFilter.reset();
    highCutFilter.reset();
}

bool PulseAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
}

void PulseAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    const float sampleRate = static_cast<float>(currentSampleRate);

    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear(i, 0, numSamples);

    // Get parameters
    const float delayTimeMs = apvts.getRawParameterValue(ParameterIDs::delayTime)->load();
    const float feedbackVal = apvts.getRawParameterValue(ParameterIDs::feedback)->load() / 100.0f;
    const bool pingPongVal = apvts.getRawParameterValue(ParameterIDs::pingPong)->load() > 0.5f;
    const float modRateVal = apvts.getRawParameterValue(ParameterIDs::modRate)->load() / 100.0f;
    const float modDepthVal = apvts.getRawParameterValue(ParameterIDs::modDepth)->load() / 100.0f;
    const float driftVal = apvts.getRawParameterValue(ParameterIDs::drift)->load() / 100.0f;
    const float lowCutVal = apvts.getRawParameterValue(ParameterIDs::lowCut)->load() / 100.0f;
    const float highCutVal = apvts.getRawParameterValue(ParameterIDs::highCut)->load() / 100.0f;
    const float diffusionVal = apvts.getRawParameterValue(ParameterIDs::diffusion)->load() / 100.0f;
    const float saturationVal = apvts.getRawParameterValue(ParameterIDs::saturation)->load() / 100.0f;
    const int modeVal = static_cast<int>(apvts.getRawParameterValue(ParameterIDs::mode)->load());
    const float mixVal = apvts.getRawParameterValue(ParameterIDs::mix)->load() / 100.0f;
    const float widthVal = apvts.getRawParameterValue(ParameterIDs::width)->load() / 100.0f;
    const float duckingVal = apvts.getRawParameterValue(ParameterIDs::ducking)->load() / 100.0f;
    const bool bypassVal = apvts.getRawParameterValue(ParameterIDs::bypass)->load() > 0.5f;

    currentMode.store(modeVal);
    bypassed.store(bypassVal);

    // Update smoothed parameters
    delayTimeSmoothed.setTargetValue(delayTimeMs);
    feedbackSmoothed.setTargetValue(feedbackVal);
    mixSmoothed.setTargetValue(mixVal);
    widthSmoothed.setTargetValue(widthVal);

    // Visualizer data
    float inputRms = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
        inputRms += buffer.getRMSLevel(ch, 0, numSamples);
    inputRms /= static_cast<float>(numChannels);
    currentRMS.store(inputRms);
    currentPeak.store(buffer.getMagnitude(0, 0, numSamples));

    if (bypassVal) return;

    // Filter coefficients
    const float lowCutFreq = 20.0f * std::pow(50.0f, lowCutVal);  // 20Hz - 1kHz
    const float highCutFreq = 1000.0f * std::pow(20.0f, highCutVal);  // 1kHz - 20kHz
    lowCutFilter.setCutoffFrequency(lowCutFreq);
    highCutFilter.setCutoffFrequency(highCutFreq);

    // Mode-specific parameters
    float modeModDepth = modDepthVal;
    float modeMod = 0.0f;
    float modeWobble = 0.0f;

    switch (modeVal) {
        case 0: // Digital - clean
            break;
        case 1: // Tape - warm, wobbly
            modeModDepth *= 1.5f;
            modeWobble = 0.3f;
            break;
        case 2: // Analog - subtle drift
            modeModDepth *= 0.8f;
            break;
        case 3: // Glitch - random freezes/stutters
            break;
    }

    // LFO increments
    const float modFreq = 0.1f + modRateVal * 9.9f;  // 0.1 - 10 Hz
    const float modInc = modFreq / sampleRate;
    const float driftInc = 0.02f / sampleRate;

    // Process samples
    const float* inputL = buffer.getReadPointer(0);
    const float* inputR = numChannels > 1 ? buffer.getReadPointer(1) : inputL;
    float* outputL = buffer.getWritePointer(0);
    float* outputR = numChannels > 1 ? buffer.getWritePointer(1) : outputL;

    for (int i = 0; i < numSamples; ++i)
    {
        const float curDelayMs = delayTimeSmoothed.getNextValue();
        const float curFeedback = feedbackSmoothed.getNextValue();
        const float curMix = mixSmoothed.getNextValue();
        const float curWidth = widthSmoothed.getNextValue();

        // Input ducking
        const float inputLevel = std::max(std::abs(inputL[i]), std::abs(inputR[i]));
        if (inputLevel > duckEnvelope)
            duckEnvelope = inputLevel;
        else
            duckEnvelope *= 0.9995f;

        const float duckGain = 1.0f - duckingVal * std::min(1.0f, duckEnvelope * 3.0f);

        // Modulation
        const float modValue = std::sin(modPhase * juce::MathConstants<float>::twoPi);
        modPhase += modInc;
        if (modPhase >= 1.0f) modPhase -= 1.0f;

        // Drift (slow random wander)
        driftPhase += driftInc;
        if (driftPhase >= 1.0f) {
            driftPhase -= 1.0f;
            driftTarget = driftDist(rng);
        }
        driftValue += (driftTarget - driftValue) * 0.001f;

        // Calculate modulated delay time
        float delayMod = modValue * modeModDepth * 20.0f;  // Up to ±20ms modulation
        delayMod += driftValue * driftVal * 10.0f;  // Up to ±10ms drift

        // Tape mode: add wow & flutter
        if (modeVal == 1) {
            delayMod += std::sin(modPhase * 0.3f * juce::MathConstants<float>::twoPi) * modeWobble * 5.0f;
        }

        const float delaySamples = std::max(1.0f, (curDelayMs + delayMod) * sampleRate / 1000.0f);

        // Glitch mode: random buffer stutters
        if (modeVal == 3) {
            glitchCounter++;
            if (!glitchActive && (rng() % 10000) < 5) {  // ~0.05% chance per sample
                glitchActive = true;
                glitchCounter = 0;
                glitchReadOffset = static_cast<float>(rng() % 1000);
            }
            if (glitchActive && glitchCounter > static_cast<int>(sampleRate * 0.05f)) {  // 50ms glitch
                glitchActive = false;
            }
        }

        // Read from delay lines with interpolation
        float readPosL = static_cast<float>(writePos) - delaySamples;
        float readPosR = readPosL;

        if (pingPongVal) {
            readPosR -= delaySamples * 0.5f;  // Offset right channel
        }

        if (glitchActive) {
            readPosL += glitchReadOffset;
            readPosR += glitchReadOffset;
        }

        // Wrap positions
        while (readPosL < 0) readPosL += kMaxDelaySamples;
        while (readPosR < 0) readPosR += kMaxDelaySamples;

        // Linear interpolation
        const int readIdxL = static_cast<int>(readPosL) % kMaxDelaySamples;
        const int readIdxL1 = (readIdxL + 1) % kMaxDelaySamples;
        const float fracL = readPosL - std::floor(readPosL);

        const int readIdxR = static_cast<int>(readPosR) % kMaxDelaySamples;
        const int readIdxR1 = (readIdxR + 1) % kMaxDelaySamples;
        const float fracR = readPosR - std::floor(readPosR);

        float delayedL = delayLineL[readIdxL] * (1.0f - fracL) + delayLineL[readIdxL1] * fracL;
        float delayedR = delayLineR[readIdxR] * (1.0f - fracR) + delayLineR[readIdxR1] * fracR;

        // Apply diffusion
        if (diffusionVal > 0.01f) {
            for (int d = 0; d < 4; ++d) {
                diffuser[0][d].feedback = diffusionVal * 0.6f;
                diffuser[1][d].feedback = diffusionVal * 0.6f;
                delayedL = diffuser[0][d].process(delayedL) * diffusionVal + delayedL * (1.0f - diffusionVal);
                delayedR = diffuser[1][d].process(delayedR) * diffusionVal + delayedR * (1.0f - diffusionVal);
            }
        }

        // Saturation in feedback path
        if (saturationVal > 0.01f) {
            const float drive = 1.0f + saturationVal * 4.0f;

            if (modeVal == 1) {  // Tape: warm, asymmetric
                delayedL = std::tanh(delayedL * drive) / drive;
                delayedR = std::tanh(delayedR * drive) / drive;
                delayedL += delayedL * delayedL * 0.1f * saturationVal;  // Even harmonics
                delayedR += delayedR * delayedR * 0.1f * saturationVal;
            } else if (modeVal == 2) {  // Analog: soft clip
                delayedL = delayedL / (1.0f + std::abs(delayedL) * drive * 0.3f);
                delayedR = delayedR / (1.0f + std::abs(delayedR) * drive * 0.3f);
            } else {  // Digital/Glitch: hard
                delayedL = std::clamp(delayedL * drive, -1.0f, 1.0f) / drive;
                delayedR = std::clamp(delayedR * drive, -1.0f, 1.0f) / drive;
            }
        }

        // Store feedback level for visualizer
        feedbackLevel.store((std::abs(delayedL) + std::abs(delayedR)) * 0.5f);

        // Write to delay lines (input + feedback)
        float feedbackL = pingPongVal ? delayedR : delayedL;
        float feedbackR = pingPongVal ? delayedL : delayedR;

        delayLineL[writePos] = inputL[i] + feedbackL * curFeedback;
        delayLineR[writePos] = inputR[i] + feedbackR * curFeedback;

        writePos = (writePos + 1) % kMaxDelaySamples;

        // Stereo width on wet signal
        if (numChannels == 2 && std::abs(curWidth - 1.0f) > 0.01f) {
            const float mid = (delayedL + delayedR) * 0.5f;
            const float side = (delayedL - delayedR) * 0.5f * curWidth;
            delayedL = mid + side;
            delayedR = mid - side;
        }

        // Apply ducking to wet signal
        delayedL *= duckGain;
        delayedR *= duckGain;

        // Mix
        outputL[i] = inputL[i] * (1.0f - curMix) + delayedL * curMix;
        outputR[i] = inputR[i] * (1.0f - curMix) + delayedR * curMix;
    }

    // Apply filters to output
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);
    lowCutFilter.process(context);
    highCutFilter.process(context);

    delayPhase.store(modPhase);
}

juce::AudioProcessorEditor* PulseAudioProcessor::createEditor()
{
    return new PulseAudioProcessorEditor(*this);
}

void PulseAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("stateVersion", kStateVersion, nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void PulseAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
    {
        auto newState = juce::ValueTree::fromXml(*xml);
        apvts.replaceState(newState);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PulseAudioProcessor();
}
