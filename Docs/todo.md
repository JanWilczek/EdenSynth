# ✅ TODO/ROADMAP

'/Library/Arturia/Presets/Pigments/Factory/Pigments 6.0/Analog Reverie'
/Library/Arturia/Presets/Pigments/User/jawi/Foo1
/Library/Arturia/Pigments/resources/internal_presets
/Library/Application Support/Native Instruments/Massive X/Presets
User presets folder:
'/Users/jawi/Documents/Native Instruments/User Content/Massive X/Presets'

Plugin folder: /Library/WolfSound/EdenSynth
Inside:
    - wavetables/
    - presets/

User presets folder:
/Users/jawi/Documents/WolfSound/EdenSynth/presets

## Type-Erased Parameters

- [x] Can we use `using TypeErasedParameter = std::variant<juce::AudioParameterFloat&, juce::AudioParameterBool&>`?
    -> From the standard "A variant is not permitted to hold references, arrays, or the type void."
    - So we are left with Visitor + Type Erasure (including External Polymorphism)
    - We want to use Type Erasure to have a "reference" variant and to store strongly typed parameter classes in a vector
    - We want to use Visitor because we want to iterate through the parameters preserving their strong types and we want to extend the set of operations in the future
    - We need to use External Polymorphism to implement the Visitor pattern (we don't have access to JUCE's parameter classes)
    - The Visitor must be a template argument so that we don't limit the set of parameter classes supported. The template argument is the base class with virtual methods for each supported type.

## Fix saving presets

- [x] Copy assets folder to '/Library/Application Support/WolfSound/EdenSynth'
- [x] **Change PresetSaver implementation to use get/set state on a PluginProcessor instance**
    - [x] Add an interface to PluginProcessor -> StateHolder
    - [x] The implementer should redirect to get/setStateInformation
    - [x] Pass StateHolder to PresetManager
    - [x] Refactor FileHelper.cpp
- [x] Combine system and user paths in the Presets class
- [x] Allow the plugin to compile again after compiler update...
    - [x] Bump JUCE version
- [x] Change the type of Visitor to as template
- [x] Implement AudioParameterInt and AudioParameterChoice support in TypeErasedParameter
- [ ] Fix parameters loaded as presets being treated as strings (?) -> the APVTS parameters are incorrectly updated.
    - [x] Add an AudioParameterChoice to 2 parameter tests
    - [x] Add an AudioParameterInt to 2 parameter tests
- [x] Rename type-erased parameter classes
    - ParameterHolder
        - ParameterContainer
        - Parameters
        - ParameterAggregator
- [x] **Extract type-erased parameter functionality to wolfsound-dsp-utils**
    - [x] Create conanfile.py in wolfsound-dsp-utils
    - [x] Add the package as a dependency in EdenSynth
    - Note: It may be more convenient to create a wrapper for wolfsound-dsp-utils in dependency_wrappers (that can get later published to ConanCenter)
- [ ] **Design & implement preset system in wolfsound-dsp-utils based on the type-erased parametersn a test file**
    - [x] Make `Parameters::from(juce::var)` and `Parameters::from(juce::Array<juce::var>)` return `std::optional` after proper data validation. We cannot use SerialisationTraits here because we are merely ensuring a correct structure of the JSON, we are not transforming it to anything else.
    - [x] Add id-based preset management instead of name-based one -> //  juce::Uuid id; `loadPreset(PresetId)`
        - [x] Move `_id` to PresetMetadata
    - [x] Implement saving presets to disk (refuse overwriting)
        - [x] Rename getPresets() to presets()
    - [x] Implement loading user presets from disk
    - [x] Migrate all parameters to parameter holder
        - [x] Add Editor creation test
        - [x] Migrate parameters one by one
            - [x] Add a `juce::AudioParameterFloat&` member to `ParameterRefs`
            - [x] Change the construction point
            - [x] Change the assignment point
            - [x] Change the GUI listener from `APVTS::SliderListener` to `juce::SliderParameterListener`
            - [x] Run *SharedCode_test* tests
            - [x] Ideally test the GUI manually
        - [x] Change widget listeners to juce::...ParameterAttachments
        - [x] Change all createAndAddParameter() calls to builder calls
        - [x] Remove APVTS from OscillatorSourceComponent
        - [x] DRY INVALID_WAVETABLE_INDEX
        - [x] Remove all references to APVTS
    - [x] Don't load XML data to APVTS
    - [x] Don't save XML data to APVTS
    - [x] Refactor all usages of wolfsound::SerializedParameters to use STL types + SerialisationTraits<>
        - [x] Remove PresetV2(SerializedParameters) constructor
    - [ ] Implement ProductionPresetRepository::savePreset()
        - [ ] Write tests for it
        - [ ] Write test for UserPresetsDataSource::createPreset()
    - [ ] Move new ParameterIdAndValue approach to wolfsound-dsp-utils
    - [ ] Move preset features to wolfsound-dsp-utils
    - [ ] Make PresetRepository::savePreset() return a result (e.g., bool)
    - [ ] Remove weird checks from OscillatorComponent and replace with bool `canBeTurnedOff`
    - [ ] Don't pass EdenAdapter to GUI classes, just parameter refs
    - [ ] Hide JSON<->Parameters parsing logic behind a better interface (?) (e.g., `ParameterParser`)
    - [ ] Refactor parameter creation so that the builder is passed to ParameterRefs constructor
    - [ ] Add use cases
        - [ ] Add save preset use case
    - [ ] When loading state or a preset, gather info on all untouched parameters; the client should be able to reset their values to defaults
    - [ ] Add a sketch of the ViewModel
    - [ ] Plug the new preset system to EdenSynth
        - [x] Move PluginEditor to eden::plugin namespace
        - [ ] Move ProductionPresetRepository and related classes to SharedCode
        - [ ] Pass a non-null PresetRepository to GetPresetsUseCase
    - [ ] Implement updating presets
    - [ ] Implement "preset modified" indication ("Preset name\*")
    - [ ] Implement deleting presets
    - [ ] Find safe filename if a preset with the given filename already exists `const auto safeFilename = findSafeFilename(safeFilename);`
    - [ ] Remove PresetManager classes
    - [ ] Add preset migration
- [ ] Bundle factory presets with the plugin as binary data and return them as "programs"
- [ ] Add signals-and-slots to wolfsound-dsp-utils based on a library of your choice (all features used in eve_control_app)

### Tests to write

// TEST(Presets, CannotUpdateFactoryPreset) {
// TEST(Presets, CanLoadExistingUserPresetUponStart) {
// TEST(Presets, SavesNewPresetToDisk) {
// TEST(Presets, CannotSavePresetWithExistingId) { // preset names do not have
// to be unique TEST(Presets, CanUpdateExistingPreset) { TEST(Presets,
// CanDeleteUserPreset) { TEST(Presets, CannotDeleteFactoryPreset) { Tests
// related to AudioProcessor's "programs" (=factory presets) ViewModel tests

### Questions

1. Should we use names or ids to identify preset? What should be given in PluginProcessor::loadPreset()? I don't see any downsides to using IDs apart from the fact that it may not be clear that we're overwriting a preset on saving (but for that we could have a separate function called `updatePreset(PresetMetadata)` <- nice, this would have the same ID!).
2. Do the Preset-related classes have good separation of concerns? Is serialization to JSON properly decoupled from the classes themselves? Can we use juce::SerialisationTraits on PresetV2? What about Parameters?
    I see that it's really difficult to use juce::SerialisationTraits<> for PresetV2 because it's difficult to indicate a fail state and SerialisationTraits<> demands that the serialized object can be default-constructed.

===
- [ ] Fix lack of *assets* folder disallowing OscillatorContainer to add necessary parameters!
  - [ ] Generate a placeholder wavetable
- [x] Save user presets in a user folder
- [ ] Remove `create*OsccillatorSource()` calls from `updateOscillatorParameters()`!
- [ ] (Write a unit test that changes the waveshaping curve and checks if it has been written)
- [x] Find a way to display the assets path error in the editor not in the processor
- [ ] Use seed value from the parameter when generating the waveshaping curve

```cpp
    AlertWindow::showMessageBoxAsync(
        AlertWindow::AlertIconType::WarningIcon, "Assets error",
        "Assets folder not found. The assets folder should be in the same "
        "directory as the plugin. The synthesiser won't play.",
        "OK");

```

```xml
<Waveshaper Spread="0.5" SpreadSeed="1" SelectedCurve="HyperbolicTangent" ChebyshevPolynomialOrder="2" />
```

## Misc

- [ ] Change fixed ".generatorName" parameter value range to flexible (based on the number of available generators)
- [ ] Add tests for wavetable index - name conversions
- [ ] Change signatures of envelope parameter setters to accept const std::variant<ADBDRParameters,ADSRParameters>&
- [ ] Test with sanitizers
- [ ] Set waveshaper curve based on waveshaper parameter values
- [ ] Write unit test for pathToExistingPreset (directory_iterator may throw)
- [ ] Add GitHub actions
- [ ] Add project CMake aliases::
- [ ] Fix compilation on Mac
- [ ] Make a cross-platform default preset
- [ ] Remove all non-real-time safe operations from the audio thread
- [ ] Make UI resizable
- [ ] Write waveshaping function to presets
- [ ] Add Ninja generator
- [ ] Make UI prettier
- [ ] Move parameter IDs to a common file | provide a tree-based parameter class abstraction
- [ ] Fix the waveshaping transfer function data race in WaveshapingTransferFunctionContainer
- [ ] There is no GUI control for waveshaping module's "auto make-up gain" parameter
- [ ] Add logging
- [ ] Improve the `EDEN_ASSERT()`

```cpp
#define EDEN_ASSERT(cond) \
    if (!cond) { \
        while (!std::debugger_attached()) { \
            std::yield; \
        } \
        std::breakpoint(); \
    }
```

- [ ] Update to JUCE 9

## Migration to CMake

- [x] Should SharedCode/include be PUBLIC for EdenSynth?
- [x] Should EdenSynth link to JUCE targets related to flag and builds?
- [x] Should EdenSynth link to JUCE stuff privately? -> I understand so
- [ ] Warning flags could be more strict on all targets
- [ ] Is juce_set_aax_sdk_path() needed if I use JUCE 8.0.7?

- [ ] Fix the following error when building:

```bash
JUCE v8.0.7
*** Leaked objects detected: 1 instance(s) of class AlertWindowImpl
JUCE Assertion failure in juce_LeakedObjectDetector.h:104
*** Leaked objects detected: 1 instance(s) of class AsyncUpdater
JUCE Assertion failure in juce_LeakedObjectDetector.h:104
*** Leaked objects detected: 1 instance(s) of class StringArray
JUCE Assertion failure in juce_LeakedObjectDetector.h:104
```



## New UI Design

- [ ] Create a new (flat) design in Figma
    - [ ] Light theme
    - [ ] Dark theme
    - [ ] Decide on the font
- [ ] Implement the design using an LnF implementer + color theme
    - [ ] Don't use images


```cpp

void getStateInformation() {
	juce::MemoryOutputStream outStream{...};
	serializer->serialize(outStream, parameters);
}

void setStateInformation() {
	juce::MemoryInputStream inStream{...};
	serializer->deserialize(inStream, parameters /* ref */);
}

//====

void getStateInformation() {
	const ?? rawParameterRepresentation = serializer->serialize(parameters);
	// write rawParameterRepresentation
}

void setStateInformation() {
	juce::MemoryInputStream inStream{...};
	const auto parameterRepresentation = serializer->deserialize(inStream);
	// map parameterRepresentation to parameters
}

```
