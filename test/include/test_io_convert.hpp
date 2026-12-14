#pragma once

#include "garbage_collector.hpp"
#include "parser.hpp"

#include <string_view>

namespace TQDF::Test {

[[nodiscard]] bool runConvertTests(
    TQDF::Guard::GarbageCollector& gc,
    TQDF::Parse::Parser& parser,
    std::string_view assetDir = "test/asset"
);
constexpr std::string_view sampleJson = R"({
  "meta": {
    "title": "TQDF Convert Test",
    "version": 2,
    "enabled": true,
    "physics": {
      "gravity": 9.81,
      "samples": [1, 2.5, "tokat", true],
      "position": {
        "x": 9.81,
        "y": 68
      }
    }
  }
})";
} // namespace TQDF::Test