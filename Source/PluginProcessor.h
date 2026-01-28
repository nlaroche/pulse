#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <random>
#include <array>

#if HAS_PROJECT_DATA
#include "ProjectData.h"
#endif

#if BEATCONNECT_ACTIVATION_ENABLED
#include <beatconnect/Activation.h>
#endif

class PulseAudioProcessor : public juce::AudioProcessor
{
public:
    PulseAudioProcessor();
    ~PulseAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }

    // Visualizer data
    float getCurrentRMS() const { return currentRMS.load(); }
    float getCurrentPeak() const { return currentPeak.load(); }
    float getDelayPhase() const { return delayPhase.load(); }
    float getFeedbackLevel() const { return feedbackLevel.load(); }
    int getCurrentMode() const { return currentMode.load(); }
    bool isBypassed() const { return bypassed.load(); }

    // BeatConnect integration
    bool hasActivationEnabled() const;
    juce::String getPluginId() const { return pluginId; }
    juce::String getApiBaseUrl() const { return apiBaseUrl; }
    juce::String getSupabaseKey() const { return supabaseKey; }

#if BEATCONNECT_ACTIVATION_ENABLED
    beatconnect::Activation* getActivation() { return activation.get(); }
#endif

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void loadProjectData();

    juce::AudioProcessorValueTreeState apvts;

    // Delay lines (stereo, up to 2 seconds at 192kHz)
    static constexpr int kMaxDelaySamples = 384000;
    std::array<float, kMaxDelaySamples> delayLineL {};
    std::array<float, kMaxDelaySamples> delayLineR {};
    int writePos = 0;

    // Allpass diffuser for smear effect
    struct AllpassFilter {
        float buffer[4096] = {};
        int writePos = 0;
        float feedback = 0.5f;
        int delayLength = 1000;

        float process(float input) {
            int readPos = (writePos - delayLength + 4096) % 4096;
            float delayed = buffer[readPos];
            float output = -input + delayed;
            buffer[writePos] = input + delayed * feedback;
            writePos = (writePos + 1) % 4096;
            return output;
        }
    };
    AllpassFilter diffuser[2][4];  // 4 allpasses per channel

    // Filters
    juce::dsp::StateVariableTPTFilter<float> lowCutFilter;
    juce::dsp::StateVariableTPTFilter<float> highCutFilter;

    // Modulation
    float modPhase = 0.0f;
    float driftPhase = 0.0f;
    std::mt19937 rng;
    std::uniform_real_distribution<float> driftDist { -1.0f, 1.0f };
    float driftValue = 0.0f;
    float driftTarget = 0.0f;

    // Ducking envelope
    float duckEnvelope = 0.0f;

    // Feedback state for filtering
    float feedbackState[2] = { 0.0f, 0.0f };

    // Parameter smoothing
    juce::SmoothedValue<float> delayTimeSmoothed;
    juce::SmoothedValue<float> feedbackSmoothed;
    juce::SmoothedValue<float> mixSmoothed;
    juce::SmoothedValue<float> widthSmoothed;

    // Glitch mode state
    int glitchCounter = 0;
    float glitchReadOffset = 0.0f;
    bool glitchActive = false;

    double currentSampleRate = 44100.0;

    // Visualizer data
    std::atomic<float> currentRMS { 0.0f };
    std::atomic<float> currentPeak { 0.0f };
    std::atomic<float> delayPhase { 0.0f };
    std::atomic<float> feedbackLevel { 0.0f };
    std::atomic<int> currentMode { 0 };
    std::atomic<bool> bypassed { false };

    // BeatConnect data
    juce::String pluginId;
    juce::String apiBaseUrl;
    juce::String supabaseKey;
    juce::var buildFlags;

#if BEATCONNECT_ACTIVATION_ENABLED
    std::unique_ptr<beatconnect::Activation> activation;
#endif

    static constexpr int kStateVersion = 1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PulseAudioProcessor)
};
