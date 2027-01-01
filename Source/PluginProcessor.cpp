#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {

struct FactoryPreset {
    const char* name;
    float mix;
    float decay;
    float preDelayMs;
    float damping;
    float lowCutHz;
    float highCutHz;
    float width;
};

constexpr FactoryPreset kFactoryPresets[] = {
    { "Dark Trap Hall",       32.0f, 76.0f, 28.0f, 55.0f, 220.0f, 5500.0f, 100.0f },
    { "Vocal Plate",          26.0f, 58.0f, 35.0f, 35.0f, 260.0f, 9000.0f,  90.0f },
    { "Wide Atmospheric Pad", 55.0f, 90.0f, 15.0f, 40.0f, 150.0f, 7500.0f, 100.0f },
    { "Guitar Arp Space",     30.0f, 64.0f, 22.0f, 45.0f, 200.0f, 7000.0f,  95.0f },
    { "Tight Studio Room",    18.0f, 32.0f,  8.0f, 60.0f, 180.0f, 6500.0f,  70.0f }
};

constexpr int kNumFactoryPresets = static_cast<int>(sizeof(kFactoryPresets) / sizeof(FactoryPreset));

} // namespace

KZSpaceReverbAudioProcessor::KZSpaceReverbAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout KZSpaceReverbAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "mix", 1 }, "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 32.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "decay", 1 }, "Decay",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 76.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "predelay", 1 }, "Pre-Delay",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.5f), 28.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "damping", 1 }, "Damping",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 55.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "lowcut", 1 }, "Low Cut",
        juce::NormalisableRange<float>(20.0f, 1000.0f, 1.0f, 0.35f), 220.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "highcut", 1 }, "High Cut",
        juce::NormalisableRange<float>(1000.0f, 20000.0f, 1.0f, 0.35f), 5500.0f,
        juce::AudioParameterFloatAttributes().withLabel("Hz")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { "width", 1 }, "Width",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    return { params.begin(), params.end() };
}

void KZSpaceReverbAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    reverbDSP.prepare(sampleRate);
    scratchBuffer.assign(static_cast<size_t>(std::max(512, samplesPerBlock)), 0.0f);

    kz::ReverbParams p;
    p.mix        = apvts.getRawParameterValue("mix")->load() * 0.01f;
    p.decay      = apvts.getRawParameterValue("decay")->load() * 0.01f;
    p.preDelayMs = apvts.getRawParameterValue("predelay")->load();
    p.damping    = apvts.getRawParameterValue("damping")->load() * 0.01f;
    p.lowCutHz   = apvts.getRawParameterValue("lowcut")->load();
    p.highCutHz  = apvts.getRawParameterValue("highcut")->load();
    p.width      = apvts.getRawParameterValue("width")->load() * 0.01f;
    reverbDSP.updateParams(p, true);
}

void KZSpaceReverbAudioProcessor::releaseResources()
{
    reverbDSP.reset();
}

bool KZSpaceReverbAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    const auto mainIn  = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainIn != juce::AudioChannelSet::mono() && mainIn != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

void KZSpaceReverbAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();
    const int numSamples             = buffer.getNumSamples();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, numSamples);

    if (numSamples <= 0 || totalNumOutputChannels <= 0)
        return;

    kz::ReverbParams p;
    p.mix        = apvts.getRawParameterValue("mix")->load() * 0.01f;
    p.decay      = apvts.getRawParameterValue("decay")->load() * 0.01f;
    p.preDelayMs = apvts.getRawParameterValue("predelay")->load();
    p.damping    = apvts.getRawParameterValue("damping")->load() * 0.01f;
    p.lowCutHz   = apvts.getRawParameterValue("lowcut")->load();
    p.highCutHz  = apvts.getRawParameterValue("highcut")->load();
    p.width      = apvts.getRawParameterValue("width")->load() * 0.01f;
    reverbDSP.updateParams(p, false);

    if (totalNumOutputChannels >= 2) {
        if (totalNumInputChannels == 1)
            buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);

        float* left  = buffer.getWritePointer(0);
        float* right = buffer.getWritePointer(1);
        reverbDSP.processStereo(left, right, numSamples);

        outputLevelL.store(buffer.getRMSLevel(0, 0, numSamples), std::memory_order_relaxed);
        outputLevelR.store(buffer.getRMSLevel(1, 0, numSamples), std::memory_order_relaxed);
    } else {
        // Mono fallback using pre-allocated scratch buffer (no RT heap allocation)
        const int blockMax = static_cast<int>(scratchBuffer.size());
        float* left = buffer.getWritePointer(0);
        int offset = 0;

        while (offset < numSamples) {
            const int chunk = std::min(blockMax, numSamples - offset);
            std::copy(left + offset, left + offset + chunk, scratchBuffer.begin());
            reverbDSP.processStereo(left + offset, scratchBuffer.data(), chunk);
            for (int i = 0; i < chunk; ++i)
                left[offset + i] = 0.5f * (left[offset + i] + scratchBuffer[static_cast<size_t>(i)]);
            offset += chunk;
        }

        const float rms = buffer.getRMSLevel(0, 0, numSamples);
        outputLevelL.store(rms, std::memory_order_relaxed);
        outputLevelR.store(rms, std::memory_order_relaxed);
    }
}

juce::AudioProcessorEditor* KZSpaceReverbAudioProcessor::createEditor()
{
    return new KZSpaceReverbAudioProcessorEditor(*this);
}

int KZSpaceReverbAudioProcessor::getNumPrograms() { return kNumFactoryPresets; }
int KZSpaceReverbAudioProcessor::getCurrentProgram() { return currentPresetIndex; }

void KZSpaceReverbAudioProcessor::setCurrentProgram(int index)
{
    applyFactoryPreset(index);
}

const juce::String KZSpaceReverbAudioProcessor::getProgramName(int index)
{
    if (index >= 0 && index < kNumFactoryPresets)
        return kFactoryPresets[index].name;
    return {};
}

void KZSpaceReverbAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

juce::StringArray KZSpaceReverbAudioProcessor::getFactoryPresetNames()
{
    juce::StringArray names;
    for (int i = 0; i < kNumFactoryPresets; ++i)
        names.add(kFactoryPresets[i].name);
    return names;
}

void KZSpaceReverbAudioProcessor::setParamValue(const juce::String& paramID, float plainValue)
{
    if (auto* param = apvts.getParameter(paramID)) {
        param->beginChangeGesture();
        param->setValueNotifyingHost(param->convertTo0to1(plainValue));
        param->endChangeGesture();
    }
}

void KZSpaceReverbAudioProcessor::applyFactoryPreset(int presetIndex)
{
    if (presetIndex < 0 || presetIndex >= kNumFactoryPresets)
        return;

    currentPresetIndex = presetIndex;
    const auto& preset = kFactoryPresets[presetIndex];

    setParamValue("mix",      preset.mix);
    setParamValue("decay",    preset.decay);
    setParamValue("predelay", preset.preDelayMs);
    setParamValue("damping",  preset.damping);
    setParamValue("lowcut",   preset.lowCutHz);
    setParamValue("highcut",  preset.highCutHz);
    setParamValue("width",    preset.width);
}

void KZSpaceReverbAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void KZSpaceReverbAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KZSpaceReverbAudioProcessor();
}
