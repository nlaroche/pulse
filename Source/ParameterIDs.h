#pragma once

namespace ParameterIDs
{
    // === DELAY SECTION ===
    inline constexpr const char* delayTime    = "delayTime";    // Delay time (ms or sync)
    inline constexpr const char* delaySync    = "delaySync";    // Tempo sync division
    inline constexpr const char* feedback     = "feedback";     // Feedback amount (0-100%)
    inline constexpr const char* pingPong     = "pingPong";     // Ping-pong mode toggle

    // === MODULATION SECTION ===
    inline constexpr const char* modRate      = "modRate";      // Modulation rate (0-100%)
    inline constexpr const char* modDepth     = "modDepth";     // Modulation depth (0-100%)
    inline constexpr const char* drift        = "drift";        // Random drift amount (0-100%)

    // === TONE SECTION ===
    inline constexpr const char* lowCut       = "lowCut";       // Low cut frequency (0-100%)
    inline constexpr const char* highCut      = "highCut";      // High cut frequency (0-100%)
    inline constexpr const char* diffusion    = "diffusion";    // Smear/diffusion (0-100%)
    inline constexpr const char* saturation   = "saturation";   // Feedback saturation (0-100%)

    // === CHARACTER MODES ===
    inline constexpr const char* mode         = "mode";         // 0=Digital, 1=Tape, 2=Analog, 3=Glitch

    // === OUTPUT ===
    inline constexpr const char* mix          = "mix";          // Dry/wet mix (0-100%)
    inline constexpr const char* width        = "width";        // Stereo width (0-200%)
    inline constexpr const char* ducking      = "ducking";      // Input ducking (0-100%)
    inline constexpr const char* bypass       = "bypass";       // Master bypass

    namespace Ranges
    {
        // Delay time: 1-2000ms
        inline constexpr float delayTimeMin = 1.0f;
        inline constexpr float delayTimeMax = 2000.0f;
        inline constexpr float delayTimeDefault = 375.0f;

        // Sync divisions: 0-15 (1/32 to 1/1 dotted)
        inline constexpr int delaySyncMin = 0;
        inline constexpr int delaySyncMax = 15;
        inline constexpr int delaySyncDefault = 7;  // 1/4 note

        // Feedback: 0-100%
        inline constexpr float feedbackMin = 0.0f;
        inline constexpr float feedbackMax = 100.0f;
        inline constexpr float feedbackDefault = 40.0f;

        // Mod rate: 0-100% (maps to 0.1-10 Hz)
        inline constexpr float modRateMin = 0.0f;
        inline constexpr float modRateMax = 100.0f;
        inline constexpr float modRateDefault = 30.0f;

        // Mod depth: 0-100%
        inline constexpr float modDepthMin = 0.0f;
        inline constexpr float modDepthMax = 100.0f;
        inline constexpr float modDepthDefault = 15.0f;

        // Drift: 0-100%
        inline constexpr float driftMin = 0.0f;
        inline constexpr float driftMax = 100.0f;
        inline constexpr float driftDefault = 10.0f;

        // Low cut: 0-100% (maps to 20Hz-1kHz)
        inline constexpr float lowCutMin = 0.0f;
        inline constexpr float lowCutMax = 100.0f;
        inline constexpr float lowCutDefault = 20.0f;

        // High cut: 0-100% (maps to 1kHz-20kHz)
        inline constexpr float highCutMin = 0.0f;
        inline constexpr float highCutMax = 100.0f;
        inline constexpr float highCutDefault = 70.0f;

        // Diffusion: 0-100%
        inline constexpr float diffusionMin = 0.0f;
        inline constexpr float diffusionMax = 100.0f;
        inline constexpr float diffusionDefault = 0.0f;

        // Saturation: 0-100%
        inline constexpr float saturationMin = 0.0f;
        inline constexpr float saturationMax = 100.0f;
        inline constexpr float saturationDefault = 20.0f;

        // Mode: 0=Digital, 1=Tape, 2=Analog, 3=Glitch
        inline constexpr int modeDefault = 1;

        // Mix: 0-100%
        inline constexpr float mixMin = 0.0f;
        inline constexpr float mixMax = 100.0f;
        inline constexpr float mixDefault = 35.0f;

        // Width: 0-200%
        inline constexpr float widthMin = 0.0f;
        inline constexpr float widthMax = 200.0f;
        inline constexpr float widthDefault = 100.0f;

        // Ducking: 0-100%
        inline constexpr float duckingMin = 0.0f;
        inline constexpr float duckingMax = 100.0f;
        inline constexpr float duckingDefault = 0.0f;
    }
}
