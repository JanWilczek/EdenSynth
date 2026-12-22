#pragma once
#include <memory>
#include <map>
#include <string>
#include <functional>
#include "ViewModel.h"
#include "PresetLoadingResult.h"
#include "PresetSavingResult.h"
#include "JuceHeader.h"
#include "Visibility.h"
#include "../source/presets/PresetV1.h"
#include "presets/Preset.h"
#include "presets/ProcessorWithPresets.h"
#include "util/LiveObservableProperty.hpp"
#include "presets/PresetRepository.h"

namespace eden::plugin {
class PresetManager;

namespace viewmodels {
/// <summary>
/// ViewModel transforming preset-related Model data
/// into View data and vice-versa.
/// </summary>
class PresetsViewModel : public ViewModel {
public:
  using PresetNameListV2 = juce::StringArray;

  explicit PresetsViewModel(ProcessorWithPresets& processorWithPresets)
      : _processor{processorWithPresets} {
    refreshPresetList();
  }

  void onSavePresetClicked();
  void onPresetNameConfirmed(const std::string& presetName) & noexcept {
    if (presetNameTaken_.value()) {
      overwritePresetConfirmationDialogVisibility_.setValue(Visibility::Visible);
    } else {
      _processor.savePreset(PresetMetadata{.name = presetName});
      presetNameInputDialogVisibility_.setValue(Visibility::Gone);
      refreshPresetList();
    }
  }
  void onPresetNameGiven(const std::string& presetName);
  void onOverwritePresetConfirmed(const std::string& presetToOverwriteName) & noexcept;
  void onSelectedPresetChanged(int selectedPresetIndex);
  void onPresetNameInputDialogCancelClicked();

  LIVE_OBSERVABLE_PROPERTY(presetNameInputDialogVisibility, Visibility)
  LIVE_OBSERVABLE_PROPERTY(presetNameTaken, bool)
  LIVE_OBSERVABLE_PROPERTY(overwritePresetConfirmationDialogVisibility, Visibility)
  LIVE_OBSERVABLE_PROPERTY(presetNameList, PresetNameListV2)
  LIVE_OBSERVABLE_PROPERTY(displayedPresetIndex, int)

private:
  void refreshPresetList();

  ProcessorWithPresets& _processor;
};
}  // namespace viewmodels
}  // namespace eden::plugin
