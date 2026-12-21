#include "utility/EdenAssert.h"
#include "presets/ProcessorWithPresets.h"

namespace eden::plugin {
void ProcessorWithPresets::loadPreset(const PresetV2& preset) & {
  const auto& parameters = preset.parameters();

  EDEN_ASSERT(1 == preset.version());  // no migrations needed
  updateParameters(parameters);

  // _currentPresetName = preset.name();
  // _isPresetModified = false; // should add an asterisk in UI if true
}

void ProcessorWithPresets::savePreset(PresetMetadata presetMetadata) & {
  // check if parameter with same name exists?

  presetMetadata.isFactory = false;

  // as this is a brand-new preset, create an ID for it
  // to overwrite existing presets use updatePreset()
  _presetsRepository->savePreset(PresetV2{/*id*/ juce::Uuid{}.toDashedString().toStdString(),
                                          presetMetadata, parameterIdsAndValues()});
}

void ProcessorWithPresets::updatePreset(PresetMetadata presetMetadata) & {
  _presetsRepository->updatePreset(PresetV2{/*id*/ juce::Uuid{}.toDashedString().toStdString(),
                                            std::move(presetMetadata), parameterIdsAndValues()});
}

void ProcessorWithPresets::renamePreset(const std::string& oldName, const std::string& newName) & {
  _presetsRepository->renamePreset(oldName, newName);
}

[[nodiscard]] std::vector<PresetV2> ProcessorWithPresets::presets() const& noexcept {
  return _presetsRepository->presets();
}

ProcessorWithPresets::ProcessorWithPresets(std::unique_ptr<PresetRepository> presetRepository)
    : _presetsRepository{std::move(presetRepository)} {}
}  // namespace eden::plugin
