#pragma once
#include <juce_events/juce_events.h>

namespace eden::plugin::util {
/**
 * @brief Calls callback \p f on the message (main, GUI) thread if such is
 * available.
 *
 * Otherwise, executes the call inline.
 *
 * @param f function to call
 */
template <typename Callable>
void callOnMessageThreadIfNotNull(Callable&& f) {
  if (const auto* messageManager = juce::MessageManager::getInstanceWithoutCreating();
      messageManager != nullptr) {
    // Execute on the GUI thread
    messageManager->callAsync(std::forward<Callable>(f));
  } else {
    // Execute inline
    f();
  }
}
}  // namespace eden::plugin::util
