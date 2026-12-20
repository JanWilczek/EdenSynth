#include <optional>
#include "gtest/gtest.h"
#include "../presets_test/TestProcessorWithPresets.h"
#include "viewmodels/PresetsViewModel.h"

namespace eden::plugin::viewmodels {
namespace {
struct FakePresetRepository : PresetRepository {
  FakePresetRepository() = default;

  std::optional<PresetV2> findPreset(const PresetId&) const override { return {}; }
  void savePreset(PresetV2 p) override { savePresetArg = std::move(p); }
  void updatePreset(PresetV2) override {}
  std::vector<PresetV2> presets() const override { return {}; }
  void deletePreset(const std::string&) override {}
  void renamePreset(const std::string&, const std::string&) noexcept override {}

  std::optional<PresetV2> savePresetArg;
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
  EXPECT_EQ(Visibility::Visible, visibility);
  testee.onPresetNameGiven("f");
  EXPECT_FALSE(testee.presetNameTaken().value());
  testee.onPresetNameGiven("fo");
  EXPECT_FALSE(testee.presetNameTaken().value());
  testee.onPresetNameGiven("foo");
  EXPECT_FALSE(testee.presetNameTaken().value());
  testee.onPresetNameConfirmed("foo");
  EXPECT_EQ(Visibility::Gone, visibility);

  // preset saved to storage with concrete parameters
  ASSERT_TRUE(presetRepository.savePresetArg.has_value());
  EXPECT_EQ("foo", presetRepository.savePresetArg->name());
  EXPECT_FALSE(presetRepository.savePresetArg->isFactory());
  EXPECT_GT(presetRepository.savePresetArg->id().length(), 0);
}
}  // namespace eden::plugin::viewmodels
