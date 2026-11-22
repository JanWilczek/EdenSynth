#include <gtest/gtest.h>
#include <wolfsound/test/wolfsound_TestAudioProcessorBase.hpp>
#include "presets/Preset.h"
#include <meta>

namespace {
template <typename T>
struct ParameterValueExtractor {
  eden::plugin::ParameterValue extract(const T& parameter) {
    return parameter.get();
  }
};

/** @brief transform parameter references in the argument to parameter IDs and
 * values */
template <typename T>
eden::plugin::ParameterIdAndValueContainer parameterIdsAndValues(
    const T& parameterHolder) {
  eden::plugin::ParameterIdAndValueContainer result;

  template for (constexpr auto member :
                std::define_static_array(std::meta::members_of(
                    ^^T, std::meta::access_context::current()))) {
    if constexpr (std::meta::is_base_of_type(^^juce::AudioProcessorParameter,
                                             std::meta::type_of(member))) {
      result.emplace_back(
          parameterHolder.[:member:]
              .getParameterID()
              .toStdString(),
              ParameterValueExtractor<
                  typename[:std::meta::remove_reference(std::meta::type_of(
                                member)):]>::extract(parameterHolder
                                                         .[:member:]));
    }
  }

  return result;
}

template <typename T, typename... Args>
T& addParameterToProcessor(juce::AudioProcessor& p, Args&&... args) {
  auto parameter = std::make_unique<T>(std::forward<Args>(args)...);
  auto& ref = *parameter;
  p.addParameter(parameter.release());
  return ref;
}

class PluginProcessorWithReflectedParameters
    : public wolfsound::TestAudioProcessorBase {
public:
  PluginProcessorWithReflectedParameters()
      : floatParam{addParameterToProcessor<juce::AudioParameterFloat>(
            *this,
            "floatParam",
            "Float Param",
            juce::NormalisableRange{1.f, 10.f},
            5.f)},
        boolParam{
            addParameterToProcessor<juce::AudioParameterBool>(*this,
                                                              "boolParam",
                                                              "Bool Param",
                                                              true)},
        intParam{addParameterToProcessor<juce::AudioParameterInt>(*this,
                                                                  "intParam",
                                                                  "Int Param",
                                                                  5,
                                                                  10,
                                                                  6)},
        choiceParam{addParameterToProcessor<juce::AudioParameterChoice>(
            *this,
            "choiceParam",
            "Choice Param",
            juce::StringArray{"choice 0", "choice 1", "choice 2"},
            1)} {}

  juce::AudioParameterFloat& floatParam;
  juce::AudioParameterBool& boolParam;
  juce::AudioParameterInt& intParam;
  juce::AudioParameterChoice& choiceParam;
};
}  // namespace

TEST(PluginProcessor, SetStateInformationRestoresStateCorrectly) {
  std::unique_ptr<juce::AudioProcessor> audioProcessor =
      std::make_unique<PluginProcessorWithReflectedParameters>();
  const auto& parameters = audioProcessor->getParameters();

  // set parameters to random values and save them
  juce::Random random{42};
  std::vector<float> parameterValues;
  parameterValues.reserve(static_cast<size_t>(parameters.size()));
  for (auto* parameter : parameters) {
    ASSERT_FALSE(parameter->getName(100).isEmpty());
    parameter->setValueNotifyingHost(random.nextFloat());
    parameterValues.push_back(parameter->getValue());
  }

  // serialize state
  juce::MemoryBlock serializedState;
  audioProcessor->getStateInformation(serializedState);

  // create a new plugin instance
  std::unique_ptr<juce::AudioProcessor> newAudioProcessor =
      std::make_unique<PluginProcessorWithReflectedParameters>();

  // deserialize state
  newAudioProcessor->setStateInformation(
      serializedState.getData(), static_cast<int>(serializedState.getSize()));

  // ensure that parameters have equal values
  ASSERT_EQ(parameters.size(), newAudioProcessor->getParameters().size());
  for (const auto& [parameter, value] :
       std::views::zip(newAudioProcessor->getParameters(), parameterValues)) {
    EXPECT_FLOAT_EQ(parameter->getValue(), value) << parameter->getName(100);
  }
}
