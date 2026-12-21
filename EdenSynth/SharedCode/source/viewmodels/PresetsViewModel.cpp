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

void PresetsViewModel::setOnPresetListChangedListener(PresetListChangedListener listener) {
  _presetListChangedListener = std::move(listener);
}

void PresetsViewModel::onOverwritePresetConfirmed(const std::string& presetToOverwriteName) {
  _processor.updatePreset(PresetMetadata{.name = presetToOverwriteName});
  overwritePresetConfirmationDialogVisibility_.setValue(Visibility::Gone);
  presetNameInputDialogVisibility_.setValue(Visibility::Gone);
}

void PresetsViewModel::refreshPresetList() {
  PresetNameListV2 presetNameList;
  std::ranges::transform(_processor.presets(), std::back_inserter(presetNameList),
                         [](const auto& preset) { return preset.name(); });
  presetNameList_.setValue(std::move(presetNameList));
}

void PresetsViewModel::showErrorDialogWithMessage(std::string message) {
  _errorDialogListeners.call([message = std::move(message)](ErrorDialogListener& l) {
    l.showErrorDialogWithMessage(message);
  });
}

auto PresetsViewModel::getPresetList() const noexcept -> PresetNameList {
  PresetNameList result;
  std::ranges::for_each(_presetList, [&](const auto& idAndPreset) {
    result[idAndPreset.first] = idAndPreset.second.name();
  });
  return result;
}

void PresetsViewModel::addErrorDialogListener(ErrorDialogListener* listener) {
  _errorDialogListeners.add(listener);
}

void PresetsViewModel::onPresetNameInputDialogCancelClicked() {
  presetNameInputDialogVisibility_.setValue(Visibility::Gone);
}
}  // namespace eden::plugin::viewmodels
