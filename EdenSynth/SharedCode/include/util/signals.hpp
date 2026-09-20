#pragma once
#include <choc/platform/choc_DisableAllWarnings.h>
#include <boost/signals2.hpp>
#include <choc/platform/choc_ReenableAllWarnings.h>

namespace eden::plugin::util {
template <typename Signature>
using signal = boost::signals2::signal<Signature>;

using scoped_connection = boost::signals2::scoped_connection;
}  // namespace eden::plugin::util
