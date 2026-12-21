#include "Processor.h"

#include <cmath>

using namespace resonant;

namespace {

juce::NormalisableRange<float> rangeFor(const ParamSpec& s) {
    if (!s.logScale) return {s.min, s.max};
    // Times: equal knob travel per doubling, the way they are heard.
    return {s.min, s.max,
            [](float lo, float hi, float x) { return lo * std::pow(hi / lo, x); },
            [](float lo, float hi, float v) { return std::log(v / lo) / std::log(hi / lo); }};
}

juce::AudioProcessorValueTreeState::ParameterLayout makeLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& s : kParams) {
        const juce::String id(s.id.data(), s.id.size());
        const juce::String name(s.name.data(), s.name.size());
        const juce::String unit(s.unit.data(), s.unit.size());
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{id, 1}, name, rangeFor(s), s.def,
            juce::AudioParameterFloatAttributes().withLabel(unit)));
    }
    return layout;
}

} // namespace

ResonantProcessor::ResonantProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "ResonantSynth", makeLayout()) {
    for (std::size_t i = 0; i < kParams.size(); ++i) {
        const juce::String id(kParams[i].id.data(), kParams[i].id.size());
        raw_[i] = state.getRawParameterValue(id);
    }
}

void ResonantProcessor::prepareToPlay(double sampleRate, int) {
    pullParameters();
    engine_.prepare(sampleRate);
}

void ResonantProcessor::reset() { engine_.reset(); }

bool ResonantProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ResonantProcessor::pullParameters() {
    for (std::size_t i = 0; i < kParams.size(); ++i) engine_.setParam(static_cast<Param>(i), raw_[i]->load());
}

void ResonantProcessor::handleMidi(const juce::MidiMessage& m) {
    if (m.isNoteOn()) engine_.noteOn(m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff()) engine_.noteOff(m.getNoteNumber());
    else if (m.isSustainPedalOn()) engine_.setSustain(true);
    else if (m.isSustainPedalOff()) engine_.setSustain(false);
    else if (m.isAllNotesOff()) engine_.allNotesOff();
    else if (m.isAllSoundOff()) engine_.reset();
}

void ResonantProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    pullParameters();
    float* left = buffer.getWritePointer(0);
    float* right = buffer.getWritePointer(1);
    const int total = buffer.getNumSamples();

    // Split the block at each MIDI event: sample-accurate without a queue in the core.
    int pos = 0;
    for (const auto meta : midi) {
        const int at = juce::jlimit(0, total, meta.samplePosition);
        if (at > pos) {
            engine_.process(left + pos, right + pos, at - pos);
            pos = at;
        }
        handleMidi(meta.getMessage());
    }
    if (total > pos) engine_.process(left + pos, right + pos, total - pos);
}

juce::AudioProcessorEditor* ResonantProcessor::createEditor() {
    // Generic controls until the sound is accepted (Phase 1); a designed UI comes later.
    return new juce::GenericAudioProcessorEditor(*this);
}

void ResonantProcessor::getStateInformation(juce::MemoryBlock& destData) {
    if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, destData);
}

void ResonantProcessor::setStateInformation(const void* data, int sizeInBytes) {
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(state.state.getType())) state.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonantProcessor(); }
