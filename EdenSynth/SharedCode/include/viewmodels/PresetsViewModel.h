#pragma once
#include <memory>
#include <map>
#include <string>
#include <functional>
#include "ViewModel.h"
#include "ErrorDialogListener.h"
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
  using PresetNameList = std::map<int, std::string>;
  using PresetNameListV2 = std::vector<std::string>;
  using PresetList = std::map<int, eden::plugin::Preset>;
  using PresetListChangedListener = std::function<void()>;
  using OnShouldOverridePresetDialogVisibilityChanged =
      std::function<void(Visibility, const std::string&)>;

  explicit PresetsViewModel(ProcessorWithPresets& processorWithPresets)
      : _processor{processorWithPresets} {
    refreshPresetList();
  }

  // new interface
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
  void onOverwritePresetConfirmed(const std::string& presetToOverwriteName);

  // old interface
  void onSelectedPresetChanged(int selectedPresetIndex);
  void setOnPresetListChangedListener(PresetListChangedListener listener);
  int getDisplayedPresetId() const noexcept { return _displayedPresetId; }
  PresetNameList getPresetList() const noexcept;
  void addErrorDialogListener(ErrorDialogListener*);
  void onShouldOverridePresetDialogVisibilityChanged(
      OnShouldOverridePresetDialogVisibilityChanged handler) {
    _onShouldOverridePresetDialogVisibilityChangedHandler = std::move(handler);
  }
  void onPresetNameInputDialogCancelClicked();

  LIVE_OBSERVABLE_PROPERTY(presetNameInputDialogVisibility, Visibility)
  LIVE_OBSERVABLE_PROPERTY(presetNameTaken, bool)
  LIVE_OBSERVABLE_PROPERTY(overwritePresetConfirmationDialogVisibility, Visibility)
  LIVE_OBSERVABLE_PROPERTY(presetNameList, PresetNameListV2)
  LIVE_OBSERVABLE_PROPERTY(displayedPresetIndex, int)

private:
  void refreshPresetList();
  void presetListChangedEvent();
  void handleLoadingResult(PresetLoadingResult result);
  void handleSavingResult(PresetSavingResult result, const std::string& presetName);
  void showErrorDialogWithMessage(std::string message);

  PresetManager* _presetManager;  // TODO: Remove
  std::function<std::vector<PresetV2>()> _getPresetsUseCase;
  PresetList _presetList;
  int _displayedPresetId{0};
  PresetListChangedListener _presetListChangedListener;
  juce::ListenerList<ErrorDialogListener> _errorDialogListeners;
  OnShouldOverridePresetDialogVisibilityChanged
      _onShouldOverridePresetDialogVisibilityChangedHandler;

  ProcessorWithPresets& _processor;
};
}  // namespace viewmodels
}  // namespace eden::plugin
