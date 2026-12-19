#pragma once
#include <optional>
#include <vector>
#include "presets/Preset.h"

namespace eden::plugin {
class PresetRepository {
public:
  PresetRepository() = default;
  virtual ~PresetRepository() = default;
  PresetRepository(const PresetRepository&) = delete;
  PresetRepository& operator=(const PresetRepository&) = delete;
  PresetRepository(PresetRepository&&) = delete;
  PresetRepository& operator=(PresetRepository&&) = delete;

  virtual std::vector<PresetV2> presets() const = 0;
  virtual std::optional<PresetV2> findPreset(const PresetId& presetId) const = 0;
  [[nodiscard]] bool contains(const PresetId& presetId) const {
    return findPreset(presetId).has_value();
  }

  virtual void savePreset(PresetV2) = 0;
  virtual void updatePreset(PresetV2) = 0;
  virtual void deletePreset(const std::string& name) = 0;
  virtual void renamePreset(const std::string& oldName, const std::string& newName) noexcept = 0;
};
}  // namespace eden::plugin