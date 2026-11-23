#include <gtest/gtest.h>
#include <wolfsound/test/wolfsound_TestAudioProcessorBase.hpp>
#include "presets/Preset.h"
#include <meta>
#include <print>

namespace {
template <typename T>
struct ParameterValueExtractor {
  static eden::plugin::ParameterValue extract(const T& parameter) {
    return parameter.get();
  }
};

template <>
struct ParameterValueExtractor<juce::AudioParameterChoice> {
  static eden::plugin::ParameterValue extract(
      const juce::AudioParameterChoice& parameter) {
    return parameter.getCurrentChoiceName().toStdString();
  }
};

/** @brief transform parameter references in the argument to parameter IDs and
 * values */
template <typename T>
eden::plugin::ParameterIdAndValueContainer parameterIdsAndValues(
    const T& parameterHolder) {
  using namespace std::meta;

  eden::plugin::ParameterIdAndValueContainer result;

  template for (constexpr auto member :
                std::define_static_array(nonstatic_data_members_of(
                    ^^T, access_context::current()))) {
    if constexpr (is_base_of_type(^^juce::AudioProcessorParameter,
                                  remove_reference(type_of(member)))) {
      result.emplace_back(
          parameterHolder.[:member:]
              .getParameterID()
              .toStdString(),
              ParameterValueExtractor<
                  typename[:remove_reference(type_of(member)):]>::
                  extract(parameterHolder.[:member:]));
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

  void getStateInformation(MemoryBlock& destData) override {
    const auto parameters = parameterIdsAndValues(*this);
    const auto serializedParameters = juce::ToVar::convert(parameters);
    if (serializedParameters.has_value()) {
      std::println("{}",
                   juce::JSON::toString(*serializedParameters).toStdString());
      juce::MemoryOutputStream memory{destData, true};
      juce::JSON::writeToStream(memory, serializedParameters.value());
    }
  }

  void setStateInformation(const void* data, int sizeInBytes) override {
    juce::MemoryInputStream inputStream{data, static_cast<size_t>(sizeInBytes),
                                        false};
    const auto deserializedParameters = juce::JSON::parse(inputStream);
    const auto parameters =
        juce::FromVar::convert<eden::plugin::ParameterIdAndValueContainer>(
            deserializedParameters.hasProperty("parameters")
                ? deserializedParameters["parameters"]
                : deserializedParameters);
    std::println("{}",
                 juce::JSON::toString(deserializedParameters).toStdString());
    if (parameters.has_value()) {
      // update(*, parameters.value());
    }
  }

  juce::AudioParameterFloat& floatParam;
  juce::AudioParameterBool& boolParam;
  juce::AudioParameterInt& intParam;
  juce::AudioParameterChoice& choiceParam;
};
}  // namespace

TEST(PluginProcessorWithReflectedParameters,
     SetStateInformationRestoresStateCorrectly) {
  PluginProcessorWithReflectedParameters processor;
  processor.floatParam = 1.f;
  processor.boolParam = false;
  processor.intParam = 5;
  processor.choiceParam = 0;

  // serialize state
  juce::MemoryBlock serializedState;
  processor.getStateInformation(serializedState);

  // reset params
  processor.floatParam = 10.f;
  processor.boolParam = true;
  processor.intParam = 10;
  processor.choiceParam = 2;

  // deserialize state
  processor.setStateInformation(serializedState.getData(),
                                static_cast<int>(serializedState.getSize()));

  // ensure that parameters have equal values
  EXPECT_FLOAT_EQ(1.f, processor.floatParam.get());
  EXPECT_FALSE(processor.boolParam.get());
  EXPECT_EQ(5, processor.intParam.get());
  EXPECT_EQ("choice 0",
            processor.choiceParam.getCurrentChoiceName().toStdString());
}
