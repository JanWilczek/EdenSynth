#pragma once
#include <memory>
#include <vector>
#include "presets/PresetRepository.h"

namespace eden::plugin {
class ProcessorWithPresets {
public:
  virtual ~ProcessorWithPresets() = default;

  void loadPreset(const PresetV2& preset) &;

  void savePreset(PresetMetadata presetMetadata) &;

  void updatePreset(PresetMetadata presetMetadata) &;

  void renamePreset(const std::string& oldName, const std::string& newName) &;

  [[nodiscard]] std::vector<PresetV2> presets() const& noexcept;

  [[nodiscard]] bool contains(const std::string& presetName) const& noexcept {
    return std::ranges::contains(presets(), presetName, &PresetV2::name);
  }

protected:
  explicit ProcessorWithPresets(std::unique_ptr<PresetRepository> presetRepository);

  [[nodiscard]] virtual ParameterIdAndValueContainer parameterIdsAndValues() & noexcept = 0;
  virtual void updateParameters(const ParameterIdAndValueContainer& parameters) & noexcept = 0;

private:
  std::unique_ptr<PresetRepository> _presetsRepository;
};
}  // namespace eden::plugin