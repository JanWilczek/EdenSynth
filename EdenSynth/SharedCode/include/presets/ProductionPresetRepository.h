#pragma once
#include <expected>
#include <filesystem>
#include "utility/EdenAssert.h"
#include "PresetLoadingResult.h"
#include "presets/Preset.h"
#include "presets/PresetRepository.h"

namespace eden::plugin {
inline std::expected<PresetV2, PresetLoadingError> presetFrom(const std::filesystem::path& path,
                                                              bool isFactory) {
  const auto presetFile = juce::File{path.c_str()};

  if (!presetFile.existsAsFile()) {
    return std::unexpected{PresetLoadingError::DoesNotExist};
  }

  if (!presetFile.hasReadAccess()) {
    return std::unexpected{PresetLoadingError::NoPermission};
  }

  juce::FileInputStream inputStream{presetFile};
  if (!inputStream.openedOk()) {
    return std::unexpected{PresetLoadingError::FailedToReadFile};
  }
  const auto presetJson = juce::JSON::parse(inputStream);
  auto presetData = juce::FromVar::convert<PresetData>(presetJson);

  if (!presetData.has_value()) {
    return std::unexpected{PresetLoadingError::InvalidFile};
  }
  presetData->metadata.isFactory = isFactory;

  return PresetV2{std::move(presetData.value())};
}

// interfaces
class UserPresetsDataSource {
public:
  virtual ~UserPresetsDataSource() = default;
  virtual std::vector<PresetV2> presets() = 0;
  virtual void createPreset(const PresetV2&) = 0;
  virtual void updatePreset(const PresetV2&) = 0;
  virtual void deletePreset(const std::string& name) noexcept = 0;
  virtual bool contains(const PresetId&) = 0;
  virtual bool containsWithName(const std::string& name) noexcept = 0;
  virtual void renamePreset(const std::string& oldName, const std::string& newName) noexcept = 0;
};

class FactoryPresetsDataSource {
public:
  virtual ~FactoryPresetsDataSource() = default;
  // factory presets can only be read, they cannot be modified
  virtual std::vector<PresetV2> presets() = 0;
};

inline std::vector<PresetV2> scanDirectoryForPresets(const auto& directoryPath, bool isFactory) {
  using namespace std::filesystem;

  if (!exists(directoryPath) || !is_directory(directoryPath)) {
    return std::vector<PresetV2>{};
  }

  auto isJson = [](const auto& entry) {
    return entry.is_regular_file() && entry.path().extension() == ".json";
  };
  auto toPreset = [=](const auto& entry) { return presetFrom(entry.path(), isFactory); };
  auto hasValue = [](const auto& opt) { return opt.has_value(); };
  auto toValue = [](const auto& opt) { return opt.value(); };

  return std::ranges::subrange(directory_iterator{directoryPath}, directory_iterator{}) |
         std::views::filter(isJson) | std::views::transform(toPreset) |
         std::views::filter(hasValue) | std::views::transform(toValue) |
         std::ranges::to<std::vector>();
}

// implementers
class FileFactoryPresetsDataSource : public FactoryPresetsDataSource {
public:
  FileFactoryPresetsDataSource(std::filesystem::path factoryPresetsPath)
      : _factoryPresetsPath{std::move(factoryPresetsPath)} {}

  std::vector<PresetV2> presets() override {
    return scanDirectoryForPresets(_factoryPresetsPath, true);
  }

private:
  std::filesystem::path _factoryPresetsPath;
};

///< summary>
/// Preset file names are derived from preset names and must be unique.
/// If the user tries to save a preset with a name that already exists,
/// it should be rejected (ideally in the ViewModel).
///</summary>
class FileUserPresetsDataSource : public UserPresetsDataSource {
public:
  static std::string filenameFrom(const std::string& presetName) {
    auto presetFilename = juce::File::createLegalFileName(presetName).toStdString() + ".json";
    auto toLower = [](char c) {
      return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    };
    std::ranges::transform(presetFilename, presetFilename.begin(), toLower);
    std::ranges::replace(presetFilename, ' ', '_');
    return presetFilename;
  }

  explicit FileUserPresetsDataSource(std::filesystem::path userPresetsPath)
      : _userPresetsPath{std::move(userPresetsPath)} {}

  std::vector<PresetV2> presets() override {
    return scanDirectoryForPresets(_userPresetsPath, false);
  }

  /// <summary>
  /// Write given preset a a JSON to disk
  /// </summary>
  void createPreset(const PresetV2& preset) override {
    const juce::File file{(_userPresetsPath / filenameFrom(preset.name())).string()};

    if (file.existsAsFile()) {
      // use updatePreset() to update an existing preset
      EDEN_ASSERT(false);
      return;
    }

    saveOrOverwrite(preset, file);
  }

  void updatePreset(const PresetV2& preset) override {
    const juce::File file{(_userPresetsPath / filenameFrom(preset.name())).string()};

    EDEN_ASSERT(file.existsAsFile());

    saveOrOverwrite(preset, file);
  }

  void deletePreset(const std::string& name) noexcept override {
    EDEN_ASSERT(containsWithName(name));
    std::error_code errorCode;
    std::filesystem::remove(_userPresetsPath / filenameFrom(name), errorCode);
    EDEN_ASSERT(!errorCode);
  }

  [[nodiscard]] bool contains(const PresetId& presetId) noexcept override {
    return std::ranges::contains(presets() | std::views::transform(&PresetV2::id), presetId);
  }

  [[nodiscard]] bool containsWithName(const std::string& name) noexcept override {
    return std::filesystem::directory_iterator{} !=
           std::ranges::find(
               std::filesystem::directory_iterator{_userPresetsPath}, filenameFrom(name),
               [](const auto& dirEntry) { return dirEntry.path().filename().string(); });
  }

  void renamePreset(const std::string& oldName, const std::string& newName) noexcept override {
    std::error_code errorCode;
    std::filesystem::rename(_userPresetsPath / oldName, _userPresetsPath / newName, errorCode);
    EDEN_ASSERT(!errorCode);
  }

private:
  static std::optional<juce::var> presetToJson(const PresetV2& preset) {
    return juce::ToVar::convert(preset.data());
  }

  static void saveOrOverwrite(const PresetV2& preset, const juce::File& file) {
    const auto maybeJson = presetToJson(preset);
    if (!maybeJson.has_value()) {
      return;
    }
    const auto& json = maybeJson.value();

    file.create();
    juce::FileOutputStream outputStream{file};
    if (outputStream.openedOk()) {
      juce::JSON::writeToStream(
          outputStream, json,
          juce::JSON::FormatOptions{}.withIndentLevel(2).withMaxDecimalPlaces(2).withSpacing(
              juce::JSON::Spacing::multiLine));

      outputStream.flush();
    }
  }

  std::filesystem::path _userPresetsPath;
};

class ProductionPresetsRepository : public PresetRepository {
public:
  template <typename T>
  ProductionPresetsRepository(T&& factoryPresetsDataSource,
                              std::unique_ptr<UserPresetsDataSource> userPresetsDataSource)
      : _factoryPresets{std::forward<T>(factoryPresetsDataSource).presets()},
        _userPresetsDataSource{std::move(userPresetsDataSource)} {
    EDEN_ASSERT(_userPresetsDataSource != nullptr);
  }

  std::optional<PresetV2> findPreset(const PresetId& presetId) const override {
    const auto currentPresets = presets();
    const auto presetIt = std::ranges::find_if(
        currentPresets, [&](const auto& preset) { return preset.id() == presetId; });

    if (presetIt != currentPresets.end()) {
      return *presetIt;
    }

    return {};
  }

  void savePreset(PresetV2 preset) override {
    EDEN_ASSERT(!_userPresetsDataSource->contains(preset.id()));

    _userPresetsDataSource->createPreset(std::move(preset));
  }

  void updatePreset(PresetV2 preset) override {
    EDEN_ASSERT(_userPresetsDataSource->containsWithName(preset.name()));

    _userPresetsDataSource->updatePreset(preset);
  }

  std::vector<PresetV2> presets() const override {
    auto presets = _userPresetsDataSource->presets();
    presets.reserve(presets.size() + _factoryPresets.size());
    presets.insert(presets.end(), _factoryPresets.begin(), _factoryPresets.end());
    return presets;
  }

  void deletePreset(const std::string& name) noexcept override {
    _userPresetsDataSource->deletePreset(name);
  }

  void renamePreset(const std::string& oldName, const std::string& newName) noexcept override {
    _userPresetsDataSource->renamePreset(oldName, newName);
  }

private:
  std::vector<PresetV2> _factoryPresets;
  std::unique_ptr<UserPresetsDataSource> _userPresetsDataSource;
};
}  // namespace eden::plugin