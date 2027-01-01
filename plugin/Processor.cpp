#include "Processor.h"
#include "Editor.h"

namespace condense {
namespace {
constexpr const char* stateType = "CONDENSE_STATE";
constexpr const char* presetNames[] = {"Drum Glue", "Parallel Room", "Vocal Level", "Mix Bus", "Kick Duck", "Init"};
constexpr std::array presetIds{"style","threshold","ratio","attack","release","knee","range","mix","makeup","output",
                               "external","hpOn","lpOn","hp","lp","autoGain"};
constexpr std::array<std::array<float, presetIds.size()>, 6> presetValues{{
    {0,-18,4,10,150,6,60,100,0,0, 0,0,0,100,8000,0},
    {1,-24,8,.2f,80,3,24,25,0,0,  0,0,0,100,8000,0},
    {2,-22,3,12,250,9,10,100,0,0, 0,0,0,100,8000,0},
    {3,-16,2,30,400,12,6,100,0,0, 0,0,0,100,8000,0},
    {0,-24,4,2,120,3,12,100,0,0,  1,0,0,100,8000,0},
    {0,-18,4,10,150,6,60,100,0,0, 0,0,0,100,8000,0}
}};

juce::NormalisableRange<float> range(float lo, float hi, float interval = 0.0f) {
    juce::NormalisableRange<float> r(lo, hi, interval);
    if (lo>0 && hi/lo>=50) r.setSkewForCentre(std::sqrt(lo*hi));
    return r;
}

// Hosts may send a switch any value between 0 and 1. Report the position it takes:
// JUCE would keep 0.2, see "off" on both sides and skip it when restoring a state.
class Switch final : public juce::AudioParameterBool {
public:
    using juce::AudioParameterBool::AudioParameterBool;
    float getValue() const override { return get() ? 1.0f : 0.0f; }
};
}

juce::AudioProcessorValueTreeState::ParameterLayout Processor::createParameterLayout() {
    using APF = juce::AudioParameterFloat;
    using APB = Switch;
    using APC = juce::AudioParameterChoice;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back(std::make_unique<APC>(juce::ParameterID{"style", 1}, "Style", juce::StringArray{"VCA", "FET", "Optical", "Vari-Mu"}, 0));
    p.push_back(std::make_unique<APF>(juce::ParameterID{"threshold", 1}, "Threshold", range(-60.0f, 0.0f, 0.01f), -18.0f, juce::AudioParameterFloatAttributes{}.withLabel(" dB")));
    p.push_back(std::make_unique<APF>(juce::ParameterID{"ratio", 1}, "Ratio", range(1.0f, 20.0f, 0.01f), 4.0f, juce::AudioParameterFloatAttributes{}.withLabel(":1")));
    p.push_back(std::make_unique<APF>(juce::ParameterID{"attack", 1}, "Attack", range(0.02f, 100.0f, 0.01f), 10.0f, juce::AudioParameterFloatAttributes{}.withLabel(" ms")));
    p.push_back(std::make_unique<APF>(juce::ParameterID{"release", 1}, "Release", range(20.0f, 2000.0f, 0.1f), 150.0f, juce::AudioParameterFloatAttributes{}.withLabel(" ms")));
    p.push_back(std::make_unique<APF>(juce::ParameterID{"knee", 1}, "Knee", range(0.0f, 24.0f, 0.01f), 6.0f, juce::AudioParameterFloatAttributes{}.withLabel(" dB")));
    p.push_back(std::make_unique<APF>(juce::ParameterID{"range", 1}, "Range", range(0.0f, 60.0f, 0.01f), 60.0f, juce::AudioParameterFloatAttributes{}.withLabel(" dB")));
    p.push_back(std::make_unique<APF>(juce::ParameterID{"mix", 1}, "Mix", range(0.0f, 100.0f, 0.01f), 100.0f, juce::AudioParameterFloatAttributes{}.withLabel(" %")));
    p.push_back(std::make_unique<APF>(juce::ParameterID{"makeup", 1}, "Makeup", range(-18.0f, 18.0f, 0.01f), 0.0f, juce::AudioParameterFloatAttributes{}.withLabel(" dB")));
    p.push_back(std::make_unique<APF>(juce::ParameterID{"output", 1}, "Output", range(-18.0f, 18.0f, 0.01f), 0.0f, juce::AudioParameterFloatAttributes{}.withLabel(" dB")));
    p.push_back(std::make_unique<APF>(juce::ParameterID{"hp", 1}, "HP", range(20.0f, 2000.0f, 1.0f), 100.0f, juce::AudioParameterFloatAttributes{}.withLabel(" Hz")));
    p.push_back(std::make_unique<APF>(juce::ParameterID{"lp", 1}, "LP", range(1000.0f, 20000.0f, 1.0f), 8000.0f, juce::AudioParameterFloatAttributes{}.withLabel(" Hz")));
    p.push_back(std::make_unique<APB>(juce::ParameterID{"hpOn", 1}, "HP On", false));
    p.push_back(std::make_unique<APB>(juce::ParameterID{"lpOn", 1}, "LP On", false));
    p.push_back(std::make_unique<APB>(juce::ParameterID{"external", 1}, "External Side Chain", false));
    p.push_back(std::make_unique<APB>(juce::ParameterID{"bypass", 1}, "Bypass", false));
    p.push_back(std::make_unique<APB>(juce::ParameterID{"autoGain", 1}, "Auto Gain", false));
    return {p.begin(), p.end()};
}

Processor::Processor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)
          .withInput("Sidechain", juce::AudioChannelSet::stereo(), false)),
      state(*this, nullptr, stateType, createParameterLayout()) {
    raw.style=state.getRawParameterValue("style");
    raw.threshold=state.getRawParameterValue("threshold");
    raw.ratio=state.getRawParameterValue("ratio");
    raw.attack=state.getRawParameterValue("attack");
    raw.release=state.getRawParameterValue("release");
    raw.knee=state.getRawParameterValue("knee");
    raw.range=state.getRawParameterValue("range");
    raw.mix=state.getRawParameterValue("mix");
    raw.makeup=state.getRawParameterValue("makeup");
    raw.output=state.getRawParameterValue("output");
    raw.hp=state.getRawParameterValue("hp");
    raw.lp=state.getRawParameterValue("lp");
    raw.hpOn=state.getRawParameterValue("hpOn");
    raw.lpOn=state.getRawParameterValue("lpOn");
    raw.external=state.getRawParameterValue("external");
    raw.bypass=state.getRawParameterValue("bypass");
    raw.autoGain=state.getRawParameterValue("autoGain");
}

Params Processor::params() const {
    Params x;
    x.style = juce::roundToInt(raw.style->load(std::memory_order_relaxed));
    x.threshold = raw.threshold->load(std::memory_order_relaxed); x.ratio = raw.ratio->load(std::memory_order_relaxed); x.attack = raw.attack->load(std::memory_order_relaxed); x.release = raw.release->load(std::memory_order_relaxed);
    x.knee = raw.knee->load(std::memory_order_relaxed); x.range = raw.range->load(std::memory_order_relaxed); x.mix = raw.mix->load(std::memory_order_relaxed); x.makeup = raw.makeup->load(std::memory_order_relaxed); x.output = raw.output->load(std::memory_order_relaxed);
    x.hp = raw.hp->load(std::memory_order_relaxed); x.lp = raw.lp->load(std::memory_order_relaxed); x.hpOn = raw.hpOn->load(std::memory_order_relaxed) > 0.5f; x.lpOn = raw.lpOn->load(std::memory_order_relaxed) > 0.5f;
    x.external = raw.external->load(std::memory_order_relaxed) > 0.5f; x.listen = monitoring.load(); x.bypass = raw.bypass->load(std::memory_order_relaxed) > 0.5f;
    x.autoGain = raw.autoGain->load(std::memory_order_relaxed) > 0.5f;
    return x;
}

bool Processor::sideConnected() const {
    return getBusCount(true) > 1 && getBus(true, 1)->isEnabled();
}

bool Processor::popMeter(Meter& meter) {
    int start1, size1, start2, size2;
    meterFifo.prepareToRead(1, start1, size1, start2, size2);
    if (size1 + size2 == 0) return false;
    meter = meterQueue[static_cast<size_t>(start1)];
    meterFifo.finishedRead(1);
    return true;
}

void Processor::prepareToPlay(double sr, int) {
    sampleRateHz = sr > 0.0 ? sr : 44100.0;
    engine.prepare(sampleRateHz);
    meterCountdown = 0;
    pending = {};
}
void Processor::releaseResources() { engine.reset(); }

bool Processor::isBusesLayoutSupported(const BusesLayout& b) const {
    const auto mainIn = b.getMainInputChannelSet();
    const auto mainOut = b.getMainOutputChannelSet();
    if (mainIn != mainOut || (mainIn != juce::AudioChannelSet::mono() && mainIn != juce::AudioChannelSet::stereo())) return false;
    if (b.inputBuses.size() > 1) {
        const auto side = b.getChannelSet(true, 1);
        if (!side.isDisabled() && side != juce::AudioChannelSet::mono() && side != juce::AudioChannelSet::stereo()) return false;
    }
    return true;
}

void Processor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0) return;
    const int channels = juce::jmin(2, getChannelCountOfBus(true, 0));
    for (int ch = channels; ch < getChannelCountOfBus(false, 0); ++ch) buffer.clear(ch, 0, n);
    float* audio[2] = {buffer.getWritePointer(0), channels > 1 ? buffer.getWritePointer(1) : nullptr};
    const float* side[2] = {nullptr, nullptr};
    int sideChannels = 0;
    if (sideConnected()) {
        auto sideBuffer = getBusBuffer(buffer, true, 1);
        sideChannels = juce::jmin(2, sideBuffer.getNumChannels());
        for (int ch = 0; ch < sideChannels; ++ch) side[ch] = sideBuffer.getReadPointer(ch);
    }
    const auto p = params();
    const int period=juce::jmax(1,juce::roundToInt(sampleRateHz/100.0));
    for (int offset=0;offset<n;) {
        if (meterCountdown<=0) meterCountdown=period;
        const int count=std::min(n-offset,meterCountdown);
        float* mainChunk[] = {audio[0]+offset, channels==2?audio[1]+offset:nullptr};
        const float* sideChunk[] = {side[0]?side[0]+offset:nullptr,side[1]?side[1]+offset:nullptr};
        const Meter m = engine.process(mainChunk,channels,sideChunk,sideChannels,count,p);
        pending.input=std::max(pending.input,m.input);
        pending.det=std::max(pending.det,m.det);
        pending.gr=std::max(pending.gr,m.gr);
        pending.out=std::max(pending.out,m.out);
        pending.autoDb=m.autoDb;
        offset+=count;
        meterCountdown-=count;
        if (meterCountdown==0) {
            auto slot=meterFifo.write(1);
            slot.forEach([this](int i){meterQueue[static_cast<size_t>(i)]=pending;});
            pending={};
        }
    }
}

juce::AudioProcessorEditor* Processor::createEditor() { return makeEditor(*this); }
const juce::String Processor::getProgramName(int i) { return i >= 0 && i < 6 ? presetNames[i] : juce::String{}; }

void Processor::loadPreset(int index) {
    index = juce::jlimit(0, 5, index);
    monitoring=false;
    for (size_t i = 0; i < presetIds.size(); ++i)
        if (auto* param = state.getParameter(presetIds[i]))
            param->setValueNotifyingHost(param->convertTo0to1(presetValues[static_cast<size_t>(index)][i]));
    presetIndex.store(index);
}

bool Processor::presetModified() const {
    const auto& values = presetValues[static_cast<size_t>(presetIndex.load())];
    for (size_t i = 0; i < presetIds.size(); ++i) {
        const auto* param = state.getParameter(presetIds[i]);
        // Compare in real units, below the finest parameter step (0.01).
        if (param && std::abs(param->convertFrom0to1(param->getValue()) - values[i]) > .005f) return true;
    }
    return false;
}

void Processor::getStateInformation(juce::MemoryBlock& dest) {
    auto tree = state.copyState();
    tree.setProperty("presetIndex", presetIndex.load(), nullptr);
    if (auto xml = tree.createXml()) copyXmlToBinary(*xml, dest);
}
void Processor::setStateInformation(const void* data, int size) {
    auto xml = getXmlFromBinary(data, size);
    if (xml == nullptr) return;
    auto tree = juce::ValueTree::fromXml(*xml);
    if (!tree.isValid() || tree.getType() != state.state.getType()) return;
    const int preset = static_cast<int>(tree.getProperty("presetIndex", 0));
    tree.removeProperty("presetIndex", nullptr);
    state.replaceState(tree);
    monitoring=false;
    presetIndex.store(juce::jlimit(0, 5, preset));
}
} // namespace condense

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new condense::Processor(); }
