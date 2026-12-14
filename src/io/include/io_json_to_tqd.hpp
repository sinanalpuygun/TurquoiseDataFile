#pragma once

#include "garbage_collector.hpp"
#include "io_writer.hpp"

#include <string>
#include <string_view>

namespace TQDF::IO {

struct JsonToTqdfResult {
    bool ok{false};
    DocumentMap sections{};
    std::string error{};
};

[[nodiscard]] JsonToTqdfResult jsonToTqdf(
    std::string_view jsonText,
    Guard::GarbageCollector& gc
);

[[nodiscard]] bool jsonFileToTqdfFile(
    std::string_view jsonPath,
    std::string_view tqdfOutPath,
    Guard::GarbageCollector& gc,
    std::string* outError = nullptr,
    bool includeExplicitTypes = true
);

} 