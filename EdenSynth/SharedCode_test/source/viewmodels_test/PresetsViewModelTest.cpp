#include "gtest/gtest.h"
#include "viewmodels/PresetsViewModel.h"

namespace eden::plugin::viewmodels {
TEST(PresetsViewModel, SavesNewPreset) {
  PresetsViewModel testee;

  testee.onSavePresetClicked();
  testee.onPresetNameGiven("foo");

  // preset saved to storage with concrete parameters
}
}  // namespace eden::plugin::viewmodels
