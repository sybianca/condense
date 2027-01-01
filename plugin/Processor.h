#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include <array>
#include <atomic>

namespace condense {

class Processor final : public juce::AudioProcessor {
public:
    Processor();
    ~Processor() override = default;

    juce::AudioProcessorValueTreeState state;
    std::atomic<int> presetIndex{0};

    std::atomic<bool> monitoring{false}; // Momentary, never serialised or automated.
    Params params() const;
    bool popMeter(Meter& meter);
    bool sideConnected() const;
    void loadPreset(int index);  // Leaves Bypass alone, so presets can be compared.
    bool presetModified() const; // True once a setting differs from the current preset.

    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }
    void reset() override { engine.reset(); meterCountdown=0; pending={}; }
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Condense"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 6; }
    int getCurrentProgram() override { return presetIndex.load(); }
    void setCurrentProgram(int index) override { loadPreset(index); }
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destinationData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    struct RawParameters {
        std::atomic<float>* style{};
        std::atomic<float>* threshold{};
        std::atomic<float>* ratio{};
        std::atomic<float>* attack{};
        std::atomic<float>* release{};
        std::atomic<float>* knee{};
        std::atomic<float>* range{};
        std::atomic<float>* mix{};
        std::atomic<float>* makeup{};
        std::atomic<float>* output{};
        std::atomic<float>* hp{};
        std::atomic<float>* lp{};
        std::atomic<float>* hpOn{};
        std::atomic<float>* lpOn{};
        std::atomic<float>* external{};

        std::atomic<float>* bypass{};
        std::atomic<float>* autoGain{};
    } raw;
    Engine engine;
    juce::AbstractFifo meterFifo{256};
    std::array<Meter, 256> meterQueue{};
    double sampleRateHz = 44100.0;
    Meter pending{};
    int meterCountdown = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Processor)
};

} // namespace condense

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();
