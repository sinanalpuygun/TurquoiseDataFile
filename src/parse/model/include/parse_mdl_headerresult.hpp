#pragma once

#include "parse_mdl_headerkind.hpp"
#include <string>

namespace TQDF::Parse::Model {
  struct HeaderResult {
    HeaderKind kind{HeaderKind::Invalid};
    std::string name{};
  };
} // namespace TQDF::Parse::Model