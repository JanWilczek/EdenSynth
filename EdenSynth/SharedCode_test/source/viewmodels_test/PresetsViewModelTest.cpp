#include <optional>
#include <vector>
#include "gtest/gtest.h"
#include "../presets_test/TestProcessorWithPresets.h"
#include "viewmodels/PresetsViewModel.h"

namespace eden::plugin::viewmodels {
namespace {
struct FakePresetRepository : PresetRepository {
  FakePresetRepository() = default;

  std::optional<PresetV2> findPreset(const PresetId&) const override { return {}; }
  void savePreset(PresetV2 p) override {
    savePresetArg = std::move(p);
    _presets.push_back(*savePresetArg);
  }
  void updatePreset(PresetV2 p) override { updatePresetArg = std::move(p); }
  std::vector<PresetV2> presets() const override { return _presets; }
  void deletePreset(const std::string&) override {}
  void renamePreset(const std::string&, const std::string&) noexcept override {}

  std::optional<PresetV2> savePresetArg = std::nullopt;
  std::optional<PresetV2> updatePresetArg = std::nullopt;

  std::vector<PresetV2> _presets{
      PresetV2{"user-preset-1", PresetMetadata{.name = "bar"}, {}},
      PresetV2{"user-preset-2", PresetMetadata{.name = "User Preset 2"}, {}}};
};
}  // namespace

TEST(PresetsViewModel, SavesNewPreset) {
  auto presetRepositoryPtr = std::make_unique<FakePresetRepository>();
  auto& presetRepository = *presetRepositoryPtr;
  PluginProcessorWithPresets processor{std::move(presetRepositoryPtr)};
  PresetsViewModel testee{processor};

  Visibility visibility;
  const auto connection = testee.presetNameInputDialogVisibility().observe(
      [&visibility](const auto& v) { visibility = v; });

  testee.onSavePresetClicked();
  EXPECT_EQ(Visibility::Visible, testee.presetNameInputDialogVisibility().value());
  testee.onPresetNameGiven("f");
  EXPECT_FALSE(testee.presetNameTaken().value());
  testee.onPresetNameGiven("fo");
  EXPECT_FALSE(testee.presetNameTaken().value());
  testee.onPresetNameGiven("foo");
  EXPECT_FALSE(testee.presetNameTaken().value());
  testee.onPresetNameConfirmed("foo");
  EXPECT_EQ(Visibility::Gone, testee.presetNameInputDialogVisibility().value());

  // preset saved to storage with concrete parameters
  ASSERT_TRUE(presetRepository.savePresetArg.has_value());
  EXPECT_EQ("foo", presetRepository.savePresetArg->name());
  EXPECT_FALSE(presetRepository.savePresetArg->isFactory());
  EXPECT_GT(presetRepository.savePresetArg->id().length(), 0);

  EXPECT_TRUE(std::ranges::contains(testee.presetNameList().value(), "foo"));
}

TEST(PresetsViewModel, OverwriteExistingPreset) {
  auto presetRepositoryPtr = std::make_unique<FakePresetRepository>();
  auto& presetRepository = *presetRepositoryPtr;
  PluginProcessorWithPresets processor{std::move(presetRepositoryPtr)};
  PresetsViewModel testee{processor};

  testee.onSavePresetClicked();
  testee.onPresetNameGiven("bar");
  EXPECT_TRUE(testee.presetNameTaken().value());
  testee.onPresetNameConfirmed("bar");
  EXPECT_EQ(Visibility::Visible, testee.overwritePresetConfirmationDialogVisibility().value());
  testee.onOverwritePresetConfirmed("bar");
  EXPECT_EQ(Visibility::Gone, testee.overwritePresetConfirmationDialogVisibility().value());
  EXPECT_EQ(Visibility::Gone, testee.presetNameInputDialogVisibility().value());
  ASSERT_TRUE(presetRepository.updatePresetArg.has_value());
  EXPECT_EQ("bar", presetRepository.updatePresetArg->name());
  EXPECT_NE("user-preset-1", presetRepository.updatePresetArg->id());  // id should update
}

TEST(PresetsViewModel, SelectingPresetChangesParameters) {
  auto presetRepositoryPtr = std::make_unique<FakePresetRepository>();
  PluginProcessorWithPresets processor{std::move(presetRepositoryPtr)};
  PresetsViewModel testee{processor};
  ASSERT_EQ(0, testee.displayedPresetIndex().value());

  testee.onSelectedPresetChanged(1);
  ASSERT_EQ(1, testee.displayedPresetIndex().value());
  // TODO: Checks for parameters?
}
}  // namespace eden::plugin::viewmodels
