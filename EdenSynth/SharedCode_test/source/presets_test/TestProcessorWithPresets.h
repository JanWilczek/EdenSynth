#pragma once
#include <wolfsound/juce/wolfsound_ParameterHolder.hpp>
#include <wolfsound/test/wolfsound_TestAudioProcessorBase.hpp>
#include "presets/ProcessorWithPresets.h"
#include "parameters/ParameterHolderUtils.h"

namespace eden::plugin {
class PluginProcessorWithPresets : public wolfsound::TestAudioProcessorBase,
                                   public ProcessorWithPresets {
public:
  explicit PluginProcessorWithPresets(std::unique_ptr<PresetRepository> presetRepository,
                                      wolfsound::JuceParameterHolder::Builder builder = {})
      : ProcessorWithPresets(std::move(presetRepository)),
        floatParam{builder.add<juce::AudioParameterFloat>("floatParam",
                                                          "Float Param",
                                                          juce::NormalisableRange{1.f, 10.f},
                                                          5.f)},
        boolParam{builder.add<juce::AudioParameterBool>("boolParam", "Bool Param", true)},
        intParam{builder.add<juce::AudioParameterInt>("intParam", "Int Param", 5, 10, 6)},
        choiceParam{builder.add<juce::AudioParameterChoice>(
            "choiceParam",
            "Choice Param",
            juce::StringArray{"choice 0", "choice 1", "choice 2"},
            1)},
        _parameters{std::move(builder).build(*this)} {}

  [[nodiscard]] ParameterIdAndValueContainer parameterIdsAndValues() & noexcept override {
    return eden::plugin::parameterIdsAndValues(_parameters);
  }

  void updateParameters(const ParameterIdAndValueContainer& parameters) & noexcept override {
    update(_parameters, parameters);
  }

  // parameters are public to enable observation (much like APVTS)
  juce::AudioParameterFloat& floatParam;
  juce::AudioParameterBool& boolParam;
  juce::AudioParameterInt& intParam;
  juce::AudioParameterChoice& choiceParam;

private:
  wolfsound::JuceParameterHolder _parameters;
};

}  // namespace eden::plugin
