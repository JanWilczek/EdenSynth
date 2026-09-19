#include "PluginEditor.h"
#include "EdenAdapter.h"
#include "FileHelper.h"
#include "PluginProcessor.h"
#include "viewmodels/PresetsViewModel.h"
#include "use_cases/GetPresetsUseCase.h"

namespace eden::plugin {
namespace {
constexpr auto PRESETS_COMPONENT_HEIGHT = 50;
constexpr auto SYNTHESIZER_CONTROLS_COMPONENTS_HEIGHT = 500;
constexpr auto EDITOR_HEIGHT = PRESETS_COMPONENT_HEIGHT + SYNTHESIZER_CONTROLS_COMPONENTS_HEIGHT;

constexpr auto GENERAL_SETTINGS_COMPONENT_WIDTH = 120;
constexpr auto GENERATOR_COMPONENT_WIDTH = 420;
constexpr auto MODIFIER_COMPONENT_WIDTH = 420;
constexpr auto OUTPUT_SETTINGS_COMPONENT_WIDTH = 80;
constexpr auto EDITOR_WIDTH = GENERAL_SETTINGS_COMPONENT_WIDTH + GENERATOR_COMPONENT_WIDTH +
                              MODIFIER_COMPONENT_WIDTH + OUTPUT_SETTINGS_COMPONENT_WIDTH;
static_assert(EDITOR_WIDTH == 1040);
}  // namespace

EdenSynthAudioProcessorEditor::EdenSynthAudioProcessorEditor(EdenSynthAudioProcessor& p,
                                                             const EdenAdapter& adapter)
    : AudioProcessorEditor(&p),
      _processor(p),
      _generalSettingsComponent(p.pluginParametersV2()),
      _generatorComponent(p.pluginParametersV2(), adapter.getPathProvider()),
      _modifierComponent(p.pluginParametersV2(), adapter),
      _outputSettingsComponent(p.pluginParametersV2()),
      _presetsComponent{
          std::make_unique<viewmodels::PresetsViewModel>(viewmodels::PresetsViewModel::Args{
              .getPresetsUseCase = GetPresetsUseCase{nullptr},
              .presetManager = p.getPresetManager(),
          })} {
  setSize(EDITOR_WIDTH, EDITOR_HEIGHT);

  addAndMakeVisible(_generalSettingsComponent);
  addAndMakeVisible(_generatorComponent);
  addAndMakeVisible(_modifierComponent);
  addAndMakeVisible(_outputSettingsComponent);
  addAndMakeVisible(_presetsComponent);
}

void EdenSynthAudioProcessorEditor::paint(Graphics& g) {
  g.fillAll(getLookAndFeel().findColour(ResizableWindow::backgroundColourId));
}

void EdenSynthAudioProcessorEditor::resized() {
  _presetsComponent.setBounds(0, 0, EDITOR_WIDTH, PRESETS_COMPONENT_HEIGHT);

  _generalSettingsComponent.setBounds(0, _presetsComponent.getY() + _presetsComponent.getHeight(),
                                      GENERAL_SETTINGS_COMPONENT_WIDTH,
                                      SYNTHESIZER_CONTROLS_COMPONENTS_HEIGHT);
  _generatorComponent.setBounds(
      _generalSettingsComponent.getX() + _generalSettingsComponent.getWidth(),
      _generalSettingsComponent.getY(), GENERATOR_COMPONENT_WIDTH,
      SYNTHESIZER_CONTROLS_COMPONENTS_HEIGHT);
  _modifierComponent.setBounds(_generatorComponent.getX() + _generatorComponent.getWidth(),
                               _generalSettingsComponent.getY(), MODIFIER_COMPONENT_WIDTH,
                               SYNTHESIZER_CONTROLS_COMPONENTS_HEIGHT);
  _outputSettingsComponent.setBounds(_modifierComponent.getX() + _modifierComponent.getWidth(),
                                     _modifierComponent.getY(), OUTPUT_SETTINGS_COMPONENT_WIDTH,
                                     SYNTHESIZER_CONTROLS_COMPONENTS_HEIGHT);
}
}  // namespace eden::plugin