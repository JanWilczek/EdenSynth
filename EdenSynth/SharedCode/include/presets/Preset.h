#pragma once
#include <string>
#include <concepts>
#include <JuceHeader.h>

namespace eden::plugin {
using PresetId = std::string;

struct PresetMetadata {
  static constexpr auto currentPresetVersion = 1;

  std::string name;
  bool isFactory = false;
  int presetVersion = currentPresetVersion;
};

using ParameterValue = std::variant<float, int, bool, std::string>;

struct ParameterIdAndValue {
  std::string id;
  ParameterValue value;

  auto operator<=>(const ParameterIdAndValue&) const = default;
};

static_assert(std::regular<ParameterIdAndValue>);

using ParameterIdAndValueContainer = std::vector<ParameterIdAndValue>;

struct PresetData {
  PresetId id;
  PresetMetadata metadata;
  ParameterIdAndValueContainer parameters;
};
}  // namespace eden::plugin

// serialization
template <>
struct juce::SerialisationTraits<eden::plugin::PresetMetadata> {
  static constexpr auto marshallingVersion = eden::plugin::PresetMetadata::currentPresetVersion;

  template <class Archive, class T>
  static void serialise(Archive& archive, T& metadata) {
    if (!archive.getVersion().has_value()) {
      // fail parsing (a workaround since there's no archive.fail() function)
      auto placeholder = 0;
      archive(named("__version__", placeholder));
      return;
    }
    if constexpr (!std::is_const_v<T>) {
      metadata.presetVersion = archive.getVersion().value();
    }
    archive(named("name", metadata.name));
  }
};

template <>
struct juce::SerialisationTraits<eden::plugin::ParameterValue> {
  static constexpr auto marshallingVersion = std::nullopt;

  template <class Archive>
  static void save(Archive& archive, const eden::plugin::ParameterValue& t) {
    std::visit([&archive](const auto& value) { archive(value); }, t);
  }

  template <class Archive>
  static void load(Archive& archive, eden::plugin::ParameterValue& t) {
    juce::var v;
    archive(v);
    if (v.isString()) {
      t = v.toString().toStdString();
    } else if (v.isInt() || v.isInt64()) {
      t = static_cast<int>(v);
    } else if (v.isDouble()) {
      t = static_cast<float>(v);
    } else if (v.isBool()) {
      t = static_cast<bool>(v);
    }
  }
};

template <>
struct juce::SerialisationTraits<eden::plugin::ParameterIdAndValue> {
  static constexpr auto marshallingVersion = std::nullopt;

  template <class Archive, class T>
  static void serialise(Archive& archive, T& t) {
    archive(named("id", t.id), named("value", t.value));
  }
};

template <>
struct juce::SerialisationTraits<eden::plugin::PresetData> {
  // PresetMetadata handles preset version
  static constexpr auto marshallingVersion = std::nullopt;

  template <class Archive, class T>
  static void serialise(Archive& archive, T& t) {
    archive(t.metadata);
    archive(named("id", t.id), named("parameters", t.parameters));
  }
};

namespace eden::plugin {
/** @brief Class representing an immutable preset */
class PresetV2 {
public:
  explicit PresetV2(PresetData data)
      : _id{std::move(data).id},
        _metadata{std::move(data).metadata},
        _parameters{std::move(data).parameters} {}

  PresetV2(PresetId id, PresetMetadata metadata, ParameterIdAndValueContainer parameters)
      : _id{std::move(id)}, _metadata{std::move(metadata)}, _parameters{std::move(parameters)} {}

  PresetV2(const PresetV2&) = default;
  PresetV2& operator=(const PresetV2&) = default;

  PresetV2(PresetV2&&) = default;
  PresetV2& operator=(PresetV2&&) = default;

  [[nodiscard]] int version() const noexcept { return _metadata.presetVersion; }

  [[nodiscard]] PresetData data() const {
    return {.id = _id, .metadata = _metadata, .parameters = _parameters};
  }

  [[nodiscard]] const ParameterIdAndValueContainer& parameters() const noexcept {
    return _parameters;
  }

  [[nodiscard]] const std::string& name() const { return _metadata.name; }
  [[nodiscard]] bool isFactory() const noexcept { return _metadata.isFactory; }
  [[nodiscard]] const PresetId& id() const noexcept { return _id; }
  [[nodiscard]] const PresetMetadata& metadata() const noexcept { return _metadata; }

private:
  PresetId _id;
  PresetMetadata _metadata;
  ParameterIdAndValueContainer _parameters;
};
}  // namespace eden::plugin
