#include <memory>
#include <vector>
#include <ranges>
#include <gtest/gtest.h>
#include <wolfsound/common/wolfsound_WhenLeavingScopeExecute.hpp>
#include "presets/Preset.h"
#include "presets/PresetRepository.h"
#include "presets/ProcessorWithPresets.h"
#include "presets/ProductionPresetRepository.h"
#include "parameters/ParameterHolderUtils.h"
#include "PresetLoadingResult.h"
#include <utility/EdenAssert.h>
#include "../TestUtils.h"
#include "TestProcessorWithPresets.h"

namespace eden::plugin {
namespace {
class EmptyFactoryPresetsDataSource : public FactoryPresetsDataSource {
public:
  std::vector<PresetV2> presets() override { return {}; }
};

static EmptyFactoryPresetsDataSource emptyFactoryPresetsDataSource;

class FakeUserPresetsDataSource : public UserPresetsDataSource {
public:
  std::vector<PresetV2> presets() override { return presetsToReturn; }

  void createPreset(const PresetV2& preset) override { presetsToReturn.push_back(preset); }

  void updatePreset(const PresetV2& preset) override {
    EDEN_ASSERT(contains(preset.id()));

    const auto it = std::ranges::find_if(
        presetsToReturn, [&preset](const auto& p) { return preset.id() == p.id(); });

    *it = preset;
  }

  bool contains(const PresetId& id) override {
    return std::ranges::contains(presetsToReturn, id,
                                 [](const auto& preset) { return preset.id(); });
  }

  bool containsWithName(const std::string& presetName) noexcept override {
    return std::ranges::contains(presetsToReturn, presetName,
                                 [](const auto& preset) { return preset.name(); });
  }

  void deletePreset(const std::string&) noexcept override { EDEN_ASSERT(false); }

  void renamePreset(const std::string&, const std::string&) noexcept override {
    EDEN_ASSERT(false);
  }

  std::vector<PresetV2> presetsToReturn;
};
}  // namespace

TEST(Presets, CanSavePreset) {
  PluginProcessorWithPresets processor{std::make_unique<ProductionPresetsRepository>(
      emptyFactoryPresetsDataSource, std::make_unique<FakeUserPresetsDataSource>())};

  processor.savePreset(PresetMetadata{
      .name = "default",
      .isFactory = false,
  });

  const auto presets = processor.presets();

  EXPECT_EQ(1u, presets.size());
}

TEST(Presets, CanLoadPreset) {
  PluginProcessorWithPresets processor{std::make_unique<ProductionPresetsRepository>(
      emptyFactoryPresetsDataSource, std::make_unique<FakeUserPresetsDataSource>())};
  processor.floatParam = 1.f;
  processor.boolParam = false;
  processor.intParam = 5;
  processor.choiceParam = 0;

  processor.savePreset(PresetMetadata{.name = "min", .isFactory = false});

  processor.floatParam = 10.f;
  processor.boolParam = true;
  processor.intParam = 10;
  processor.choiceParam = 2;

  const auto presets = processor.presets();
  ASSERT_EQ(1u, presets.size());
  EXPECT_EQ("min", presets.front().name());
  EXPECT_FALSE(presets.front().id().empty());
  processor.loadPreset(presets.front());

  EXPECT_FLOAT_EQ(1.f, processor.floatParam.get());
  EXPECT_FALSE(processor.boolParam.get());
  EXPECT_EQ(5, processor.intParam.get());
  EXPECT_EQ("choice 0", processor.choiceParam.getCurrentChoiceName().toStdString());
}

TEST(Presets, CannotLoadNonexistingPreset) {
  PluginProcessorWithPresets processor{std::make_unique<ProductionPresetsRepository>(
      emptyFactoryPresetsDataSource, std::make_unique<FakeUserPresetsDataSource>())};
  processor.floatParam = 1.f;
  processor.boolParam = false;
  processor.intParam = 5;
  processor.choiceParam = 0;

  processor.loadPreset(PresetV2{"user-preset-1", PresetMetadata{.name = ""}, {}});

  EXPECT_FLOAT_EQ(1.f, processor.floatParam.get());
  EXPECT_FALSE(processor.boolParam.get());
  EXPECT_EQ(5, processor.intParam.get());
  EXPECT_EQ("choice 0", processor.choiceParam.getCurrentChoiceName().toStdString());
}

namespace {
const auto& factoryPresetsPath() {
  static const auto result = testAssetsPath() / "factory_presets";
  return result;
}

const auto& userPresetsPath() {
  static const auto result = testAssetsPath() / "user_presets";
  return result;
}
}  // namespace

TEST(Presets, CanLoadFactoryPresetUponStart) {
  FileFactoryPresetsDataSource factoryPresetsDataSource{factoryPresetsPath()};
  PluginProcessorWithPresets processor{std::make_unique<ProductionPresetsRepository>(
      factoryPresetsDataSource, std::make_unique<FakeUserPresetsDataSource>())};

  ASSERT_EQ(1u, processor.presets().size());
  EXPECT_TRUE(processor.presets().front().isFactory());
  processor.loadPreset(processor.presets().front());

  EXPECT_FLOAT_EQ(1.f, processor.floatParam.get());
  EXPECT_FALSE(processor.boolParam.get());
  EXPECT_EQ(5, processor.intParam.get());
  EXPECT_EQ("choice 0", processor.choiceParam.getCurrentChoiceName().toStdString());
}

TEST(ProductionPresetsRepository, ScansUserAndFactoryPresetsUponStart) {
  FileFactoryPresetsDataSource factoryPresetsDataSource{factoryPresetsPath()};
  auto userPresetsDataSource = std::make_unique<FakeUserPresetsDataSource>();
  userPresetsDataSource->presetsToReturn.emplace_back("user-preset-1",
                                                      PresetMetadata{
                                                          .name = "user-preset-1",
                                                          .isFactory = false,
                                                      },
                                                      ParameterIdAndValueContainer{});
  userPresetsDataSource->presetsToReturn.emplace_back("user-preset-2",
                                                      PresetMetadata{
                                                          .name = "user-preset-2",
                                                          .isFactory = false,
                                                      },
                                                      ParameterIdAndValueContainer{});
  ProductionPresetsRepository testee{factoryPresetsDataSource, std::move(userPresetsDataSource)};

  const auto& presets = testee.presets();

  EXPECT_EQ(3u, presets.size());
  EXPECT_TRUE(std::ranges::contains(presets, "user-preset-1",
                                    [](const auto& preset) { return preset.name(); }));
  EXPECT_TRUE(std::ranges::contains(presets, "user-preset-2",
                                    [](const auto& preset) { return preset.name(); }));
}

TEST(ProductionPresetsRepository, SavesAndLoadsNewPreset) {
  auto userPresetsDataSource = std::make_unique<FakeUserPresetsDataSource>();
  ProductionPresetsRepository testee{emptyFactoryPresetsDataSource,
                                     std::move(userPresetsDataSource)};

  testee.savePreset(PresetV2{"user-preset-1",
                             PresetMetadata{
                                 .name = "",
                                 .isFactory = false,
                             },
                             ParameterIdAndValueContainer{{.id = "parameter1", .value = 0}}});

  ASSERT_EQ(1u, testee.presets().size());
  const auto maybePreset = testee.findPreset("user-preset-1");
  ASSERT_TRUE(maybePreset.has_value());
  ASSERT_EQ(0, std::get<int>(maybePreset->parameters().front().value));
}

TEST(ProductionPresetsRepository, UpdatesAndLoadsExistingPreset) {
  auto userPresetsDataSource = std::make_unique<FakeUserPresetsDataSource>();
  auto userPreset = PresetV2{"user-preset-1",
                             PresetMetadata{
                                 .name = "User Preset 1",
                                 .isFactory = false,
                             },
                             ParameterIdAndValueContainer{{.id = "parameter1", .value = 0}}};
  userPresetsDataSource->presetsToReturn.push_back(userPreset);
  ProductionPresetsRepository testee{emptyFactoryPresetsDataSource,
                                     std::move(userPresetsDataSource)};

  testee.updatePreset(PresetV2{"user-preset-1", userPreset.metadata(),
                               ParameterIdAndValueContainer{{
                                   .id = userPreset.parameters().front().id,
                                   .value = 1,
                               }}});

  ASSERT_EQ(1u, testee.presets().size());
  const auto maybePreset = testee.findPreset("user-preset-1");
  ASSERT_TRUE(maybePreset.has_value());
  ASSERT_EQ(1, std::get<int>(maybePreset->parameters().front().value));
}

TEST(FileUserPresetsDataSource, SavesAndLoadsPresetsToDisk) {
  const wolfsound::WhenLeavingScopeExecute cleanup{[&] {
    std::for_each(std::filesystem::directory_iterator{userPresetsPath()},
                  std::filesystem::directory_iterator{}, [](const auto& entry) {
                    if (entry.path().extension() == ".json") {
                      std::filesystem::remove(entry.path());
                    }
                  });
  }};

  const PresetV2 presetToSave{"user-preset-1",
                              PresetMetadata{
                                  .name = "User Preset 1",
                                  .isFactory = false,
                              },
                              {{.id = "param1", .value = 10}}};
  {
    FileUserPresetsDataSource testee{userPresetsPath()};
    testee.createPreset(presetToSave);
  }

  FileUserPresetsDataSource testee{userPresetsPath()};
  ASSERT_TRUE(testee.contains("user-preset-1"));
  const auto presets = testee.presets();

  ASSERT_EQ(1u, presets.size());
  const auto& savedPreset = presets.front();
  EXPECT_EQ(presetToSave.id(), savedPreset.id());
  EXPECT_EQ(presetToSave.name(), savedPreset.name());
  EXPECT_FALSE(savedPreset.isFactory());

  EXPECT_EQ(presetToSave.parameters(), savedPreset.parameters());
}

TEST(FileUserPresetsDataSource, DeletesExistingPresetFromDisk) {
  const wolfsound::WhenLeavingScopeExecute cleanup{[&] {
    std::for_each(std::filesystem::directory_iterator{userPresetsPath()},
                  std::filesystem::directory_iterator{}, [](const auto& entry) {
                    if (entry.path().extension() == ".json") {
                      EXPECT_TRUE(false);  // failure to remove the preset file
                      std::filesystem::remove(entry.path());
                    }
                  });
  }};

  const PresetV2 presetToSave{"user-preset-1",
                              PresetMetadata{
                                  .name = "User Preset 1",
                                  .isFactory = false,
                              },
                              {{.id = "param1", .value = 10}}};
  {
    FileUserPresetsDataSource testee{userPresetsPath()};
    testee.createPreset(presetToSave);
  }
  FileUserPresetsDataSource testee{userPresetsPath()};
  EXPECT_TRUE(testee.contains("user-preset-1"));

  testee.deletePreset("User Preset 1");
}

TEST(FileUserPresetsDataSource, SanitizesFilename) {
  EXPECT_EQ("user_preset_1.json", FileUserPresetsDataSource::filenameFrom("User Preset 1"));
  EXPECT_EQ("user_preset%!$_2.json", FileUserPresetsDataSource::filenameFrom("User Preset%!@#$ 2"));
}

TEST(PresetSerialization, CanDeserializeJsonToPresetData) {
  const auto presetData = juce::FromVar::convert<PresetData>(
      juce::JSON::parse(juce::File{(factoryPresetsPath() / "min.json").string()}));
  ASSERT_TRUE(presetData.has_value());
  EXPECT_EQ("min-preset-id", presetData->id);
  EXPECT_EQ("Min (Factory Preset)", presetData->metadata.name);
  EXPECT_EQ(1, presetData->metadata.presetVersion);
  const auto& parameters = presetData->parameters;
  ASSERT_EQ(4u, parameters.size());
  EXPECT_EQ("floatParam", parameters[0].id);
  EXPECT_EQ(1.f, std::get<float>(parameters[0].value));
  EXPECT_EQ("boolParam", parameters[1].id);
  EXPECT_FALSE(get<bool>(parameters[1].value));
  EXPECT_EQ("intParam", parameters[2].id);
  EXPECT_EQ(5, get<int>(parameters[2].value));
  EXPECT_EQ("choiceParam", parameters[3].id);
  EXPECT_EQ("choice 0", get<std::string>(parameters[3].value));
}
}  // namespace eden::plugin
