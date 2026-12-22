#include "viewmodels/PresetsViewModel.h"
#include "PresetLoadingResult.h"
#include "PresetManager.h"
#include <algorithm>
#include <iterator>
#include <utility/EdenAssert.h>

namespace eden::plugin::viewmodels {
void PresetsViewModel::onSavePresetClicked() {
  presetNameInputDialogVisibility_.setValue(Visibility::Visible);
}

void PresetsViewModel::onPresetNameGiven(const std::string& presetName) {
  presetNameTaken_.setValue(_processor.contains(presetName));
}

void PresetsViewModel::onSelectedPresetChanged(int selectedPresetIndex) {
  EDEN_ASSERT(0 <= selectedPresetIndex);
  EDEN_ASSERT(selectedPresetIndex < static_cast<int>(presetNameList_.value().size()));
  displayedPresetIndex_.setValue(selectedPresetIndex);
  // TODO: load the preset
}

void PresetsViewModel::onOverwritePresetConfirmed(
    const std::string& presetToOverwriteName) & noexcept {
  _processor.updatePreset(PresetMetadata{.name = presetToOverwriteName});
  overwritePresetConfirmationDialogVisibility_.setValue(Visibility::Gone);
  presetNameInputDialogVisibility_.setValue(Visibility::Gone);
}

void PresetsViewModel::refreshPresetList() {
  PresetNameListV2 presetNameList;
  std::ranges::for_each(_processor.presets(), [&presetNameList](const auto& preset) {
    presetNameList.add(preset.name());
  });
  presetNameList_.setValue(std::move(presetNameList));
}

void PresetsViewModel::onPresetNameInputDialogCancelClicked() {
  presetNameInputDialogVisibility_.setValue(Visibility::Gone);
}
}  // namespace eden::plugin::viewmodels
